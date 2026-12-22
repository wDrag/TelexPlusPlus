// Telex++ · Windows foreground routing · Cong Vinh Hoang · GPL-3.0-only
#pragma once
#include "Preferences.h"

// The last real destination survives the switcher, our own UI and gaps in focus.
// Only its executable name is used for the existing per-app preference store.
class Focus {
    HWND destination=nullptr;
    wstring app;
    bool pending=false, released=false;
    unsigned nextAlt=0;
public:
    bool switching() const { return pending; }
    void beginSwitch() { pending=true; released=false; }
    bool deferKey(unsigned vk,bool down,bool altHeld);
    unsigned finishSwitch();
    bool bypass=true;
    bool browser=false, metro=false;

    const wstring& application() const { return app; }
    void interrupt(input::Context &typing);
    bool enter(HWND target,const wstring &exe,const wchar_t *cls,Preferences &prefs);
};
