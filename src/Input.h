// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#pragma once
#include "Word.h"

namespace input {
enum Modifier : unsigned { Ctrl=1, Alt=2, Win=4, Shift=8 };
enum Command { None, Toggle, Convert };
struct Stroke {
    unsigned vk;
    bool down;
    bool caps = false;
};
struct Edit {
    unsigned remove = 0;
    wstring insert;
    bool consume = false;
    bool delimiter = false;
    Command command = None;
};
bool excluded(const vector<wstring>& names, const wstring& exe);
bool chromium(const wstring &exe);

class Context {
    bool ended=false, longToken=false, passthrough=false, capitalize=false, sentence=false;
    bool modifierOnly=false;
    unsigned modifiers=0, chord=0;
    unsigned charheld=0;
    unsigned keys[8]={};
    void endToken();
    Edit shortcut(unsigned vk, bool down);
public:
    void reset();
    Edit handle(Stroke event, bool bypass=false, bool foreignLayout=false);
    unsigned flags() const { return modifiers; }
};
}
