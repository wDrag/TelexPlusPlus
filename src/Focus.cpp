// Telex++ · Windows foreground routing · Cong Vinh Hoang · GPL-3.0-only
#include "Focus.h"

namespace {
bool transient(const wstring &exe,const wchar_t *cls) {
    // Limit shell filtering to overlays. File Explorer and regular CoreWindow
    // applications are real destinations and must keep their own settings.
    if(!_wcsicmp(cls,L"MultitaskingViewFrame") || !_wcsicmp(cls,L"TaskSwitcherWnd") ||
       !_wcsicmp(cls,L"#32771"))return true;
    if(!_wcsicmp(exe.c_str(),L"explorer.exe"))
        return !_wcsicmp(cls,L"Shell_TrayWnd") || !_wcsicmp(cls,L"Shell_SecondaryTrayWnd") ||
               !_wcsicmp(cls,L"NotifyIconOverflowWindow") || !_wcsicmp(cls,L"TopLevelWindowForOverflowXamlIsland");
    return !_wcsicmp(cls,L"Windows.UI.Core.CoreWindow") &&
           (!_wcsicmp(exe.c_str(),L"ShellExperienceHost.exe") || !_wcsicmp(exe.c_str(),L"ShellHost.exe"));
}
}

bool Focus::deferKey(unsigned vk,bool down,bool altHeld) {
    if(!pending)return false;
    const bool menu=vk==VK_MENU || vk==VK_LMENU || vk==VK_RMENU;
    // A second Alt press can arrive while a preview still has focus. Wait
    // for Tab before deciding whether this is another cycle or a shortcut.
    if(menu && !down)released=true;
    if(menu && down && released) {
        released=false;
        nextAlt=vk;
        return true;
    }
    if(down && altHeld && vk==VK_TAB)nextAlt=0;
    if(nextAlt && (menu || down))return false;
    return !down || altHeld;
}

unsigned Focus::finishSwitch() {
    pending=false;
    unsigned alt=nextAlt;
    nextAlt=0;
    return alt;
}

void Focus::interrupt(input::Context &typing) {
    typing.reset();
    bypass=true;
}

bool Focus::enter(HWND target,const wstring &exe,const wchar_t *cls,Preferences &prefs) {
    bypass=true;
    if(pending || !target || exe.empty() || transient(exe,cls))return false;
    bool same=target==destination && exe==app;
    destination=target;
    app=exe;
    if(input::excluded(exclusions,app))return false;
    bypass=false;
    browser=input::chromium(app);
    metro=!wcscmp(cls,L"ApplicationFrameWindow") || !wcscmp(cls,L"Windows.UI.Core.CoreWindow");
    if(same)return false;

    const int language=vLanguage, code=vCodeTable;
    prefs.restore(app);
    return language!=vLanguage || code!=vCodeTable;
}
