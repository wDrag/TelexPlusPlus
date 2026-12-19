// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#pragma once
#include "Preferences.h"
#include <commctrl.h>
#include <shellapi.h>
#include "Version.h"

namespace desktop {
    wstring executable();
    bool registration(bool enabled);
    bool shortcut(bool enabled);
    bool paste(const wstring &value,HWND owner);
    bool convert(HWND owner);
    void macroFile(HWND window,bool load);
    wstring chooseApp(HWND window);
    wstring binding(int packed);
    HICON icon(wchar_t letter, int size = GetSystemMetrics(SM_CXSMICON));
    HMENU menu();
    wstring status();
    enum Id { Settings=5000, Toggle, Spell, Smart, MacrosEnabled, Macros, Codes,
        QuickConvert, Information, Quit, Method=5020, Encoding=5030 };
}
