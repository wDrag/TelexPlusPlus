// Word interface for Telex++ by Cong Vinh Hoang, 19 December 2026.
// Included from Engine.cpp to operate on the original engine's bounded
// buffers. Only offsets are needed to undo multikey letters.
#include "Word.h"

namespace word {
namespace {
Byte units[MAX_BUFF];
bool skip = false;
bool frozen = false;
wstring expansion;

wstring render(Uint32 code) {
    if (code & PURE_CHARACTER_MASK) return wstring(1, wchar_t(code));
    if (!(code & CHAR_CODE_MASK)) {
        auto key = keyCodeToCharacter(code);
        return wstring(1, key ? wchar_t(key) : wchar_t(code));
    }
    const Uint16 packed = Uint16(code);
    if (vCodeTable == 3 && (packed >> 13) >= 1 && (packed >> 13) <= 5)
        return wstring(1, packed & 0x1fff) + wchar_t(_unicodeCompoundMark[(packed >> 13)-1]);
    if ((vCodeTable == 2 || vCodeTable == 4) && (packed >> 8))
        return wstring(1, packed & 255) + wchar_t(packed >> 8);
    return wstring(1, packed);
}

}

void clear() {
    startNewSession();
    _spaceCount = _upperCaseStatus = 0;
    _typingStates.clear();
    _specialChar.clear();
    hMacroKey.clear();
    hMacroData.clear();
    frozen = skip = false;
    expansion.clear();
    std::fill_n(TypingWord, MAX_BUFF, 0u);
    std::fill_n(KeyStates, MAX_BUFF, 0u);
}

bool empty() { return !_index; }
void skipSpelling() { skip = true; tempDisableKey = false; }

wstring surface() {
    if (frozen) return expansion;
    wstring text;
    for (unsigned n=0; n<_index; ++n) text += render(GET(TypingWord[n]));
    return text;
}

bool append(unsigned key, bool upper, bool literal) {
    if (_index >= MAX_BUFF-3 || _stateIndex >= MAX_BUFF-2 || frozen) return false;
    const auto vk = static_cast<Uint16>(key);
    const int oldSize = _index;
    const int offset = _stateIndex;
    hCode = vDoNothing;
    hBPC = hNCC = 0;
    isChanged = isRestoredW = false;
    insertState(vk,upper);
    if (literal) {
        insertKey(vk,upper,false);
    } else {
        const int spelling = vCheckSpelling;
        if (skip) vCheckSpelling = 0;
        if (!IS_SPECIALKEY(vk) || tempDisableKey) {
            if (vQuickTelex && IS_QUICK_TELEX_KEY(vk)) handleQuickTelex(vk, upper);
            else insertKey(vk,upper);
        } else {
            handleMainKey(vk,upper);
        }
        if (hCode == vRestore) insertKey(vk,upper);
        if (!vFreeMark && !IS_KEY_D(vk)) checkGrammar(0);
        vCheckSpelling = spelling;
    }
    if (_index > oldSize) units[oldSize] = offset;
    return true;
}

bool erase() {
    if (!_index || frozen) return false;
    --_index;
    _stateIndex = units[_index];
    TypingWord[_index] = 0;
    tempDisableKey = false;
    if (!_index) clear();
    else {
        if (vCheckSpelling && !skip) checkSpelling();
        if (!vFreeMark) checkGrammar(0);
    }
    return true;
}

void finish(bool allowMacros) {
    if (!_index || frozen) return;
    if (allowMacros) {
        vector<Uint32> token(TypingWord,TypingWord+_index), result;
        if (findMacro(token,result)) {
            for (auto v:result) expansion += render(v);
            frozen = true;
            return;
        }
    }
    if (!vLanguage) return;
    if ((vQuickStartConsonant || vQuickEndConsonant) && !tempDisableKey && checkQuickConsonant()) {
        expansion = surface();
        frozen = true;
        return;
    }
    if (skip || !vCheckSpelling || !vRestoreIfWrongSpelling) return;
    checkSpelling(true);
    if (!tempDisableKey) {
        tempDisableKey = false;
        return;
    }
    // Restore only from this word. A later edit must not reuse a prefix
    // from a previous window, a discarded token or a cancelled modifier.
    _index = _stateIndex;
    for (Byte n=0;n<_index;++n) {
        TypingWord[n] = KeyStates[n];
        units[n] = n;
    }
}
}
