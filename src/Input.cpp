// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#include "Input.h"
#include <algorithm>

namespace input {
bool excluded(const vector<wstring>& names, const wstring& exe) {
    return any_of(names.begin(), names.end(), [&](const wstring &n) {
        return !n.empty() && CompareStringOrdinal(n.c_str(),-1,exe.c_str(),-1,TRUE)==CSTR_EQUAL;
    });
}
bool chromium(const wstring &exe) {
    static const vector<wstring> browsers = {
        L"chrome.exe",L"msedge.exe",L"chromium.exe",L"brave.exe",L"browser.exe",
        L"vivaldi.exe",L"opera.exe",L"opera_gx.exe",L"arc.exe",L"coccoc.exe"
    };
    return excluded(browsers,exe);
}

void Context::endToken() {
    word::clear();
    ended=longToken=passthrough=false;
}
void Context::reset() {
    endToken();
    capitalize=sentence=modifierOnly=false;
    modifiers=chord=charheld=0;
    fill_n(keys,8,0u);
}

namespace {
int modifier(unsigned vk) {
    switch (vk) {
    case VK_LCONTROL: case VK_CONTROL: return 0;
    case VK_RCONTROL: return 1;
    case VK_LMENU: case VK_MENU: return 2;
    case VK_RMENU: return 3;
    case VK_LWIN: return 4;
    case VK_RWIN: return 5;
    case VK_LSHIFT: case VK_SHIFT: return 6;
    case VK_RSHIFT: return 7;
    default: return -1;
    }
}
Command match(unsigned vk,unsigned flags) {
    if (!flags && vk==254) return None;
    for (Command cmd:{Toggle,Convert}) {
        unsigned binding = cmd==Toggle ? vSwitchKeyStatus : convertToolHotKey;
        if ((binding&255)==vk && ((binding>>8)&15)==flags) return cmd;
    }
    return None;
}
Edit diff(const wstring &oldText,const wstring &next) {
    size_t i=0;
    while(i<oldText.size() && i<next.size() && oldText[i]==next[i]) ++i;
    return {unsigned(oldText.size()-i), next.substr(i), true};
}
bool symbol(unsigned vk) {
    return (vk>=VK_OEM_1 && vk<=VK_OEM_3) || (vk>=VK_OEM_4 && vk<=VK_OEM_8) ||
           vk==VK_OEM_102 || (vk>=VK_MULTIPLY && vk<=VK_DIVIDE);
}
}

Edit Context::shortcut(unsigned vk,bool down) {
    Edit out;
    const int m=modifier(vk);
    if (m>=0) {
        if (down && !keys[m]) {
            if (!modifiers) modifierOnly=true;
            keys[m]=1;
            modifiers |= 1u<<(m/2);
            chord=modifiers;
        }
        if (!down && keys[m]) {
            keys[m]=0;
            if (!keys[m^1]) modifiers &= ~(1u<<(m/2));
            if (modifierOnly && !modifiers) {
                out.command=match(254,chord);
                if (out.command==None && chord==Ctrl && vTempOffSpelling) word::skipSpelling();
                if (out.command==None && chord==Alt && vTempOffOpenKey) passthrough=true;
                modifierOnly=false;
            }
        }
    } else if (vk==charheld) {
        out.consume=true;
        if (!down) charheld=0;
    } else if (down) {
        modifierOnly=false;
        out.command=match(vk,modifiers);
        if (out.command!=None) { out.consume=true; charheld=vk; }
    }
    if (out.command!=None) endToken();
    return out;
}

Edit Context::handle(Stroke event,bool bypass,bool foreignLayout) {
    const unsigned vk=event.vk;
    if (bypass) { reset(); return {}; }
    auto action=shortcut(vk,event.down);
    if (modifier(vk)>=0 || !event.down || action.command!=None || action.consume) return action;
    if ((modifiers & (Ctrl|Alt|Win)) || (foreignLayout && !vOtherLanguage)) {
        endToken(); capitalize=sentence=false; return {};
    }
    if (!vLanguage && !(vUseMacro && vUseMacroInEnglishMode)) {
        endToken(); return {};
    }
    if (vk==VK_CAPITAL) return {};
    bool shift=(modifiers&Shift)!=0;
    bool letter=vk>='A' && vk<='Z';
    bool number=vk>='0' && vk<='9';
    if (vk==VK_BACK) {
        capitalize=sentence=false;
        if (ended) { ended=false; return {}; }
        wstring previous=word::surface();
        if (longToken || !word::erase()) { endToken(); return {}; }
        auto delta=diff(previous,word::surface());
        if (delta.remove==1 && delta.insert.empty()) return {};
        return delta;
    }
    if (vk==VK_SPACE || vk==VK_RETURN || vk==VK_TAB || symbol(vk) || (number && shift)) {
        if (vUpperCaseFirstChar) {
            capitalize=vk==VK_RETURN || (sentence && vk==VK_SPACE);
            if (vk!=VK_SPACE) sentence=(!shift && vk==VK_OEM_PERIOD) ||
                (shift && (vk==VK_OEM_2 || vk=='1'));
        }
        if (ended || longToken || passthrough || word::empty()) { endToken(); return {}; }
        auto prior=word::surface();
        word::finish(vUseMacro && (vLanguage || vUseMacroInEnglishMode));
        auto result=word::surface();
        ended=true;
        if (prior==result) return {};
        auto delta=diff(prior,result);
        delta.delimiter=true;
        return delta;
    }
    if (!letter && !number) { endToken(); capitalize=sentence=false; return {}; }
    if (ended) endToken();
    if (longToken || passthrough) return {};
    auto before=word::surface();
    bool upper=letter && (event.caps!=shift);
    bool raw=!vLanguage || (number && (vInputType!=vVNI || word::empty()));
    bool success=word::append(vk,upper || (capitalize && letter && vLanguage),raw);
    capitalize=sentence=false;
    if (!success) { word::clear(); longToken=true; return {}; }
    auto after=word::surface();
    wchar_t physical=letter && !upper ? wchar_t(vk+32) : wchar_t(vk);
    if (after==before+physical) return {};
    return diff(before,after);
}
}
