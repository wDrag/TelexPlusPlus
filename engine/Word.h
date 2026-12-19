// Telex++ for Windows · Cong Vinh Hoang · GPL-3.0-only
#pragma once
#include "Engine.h"

// One editing context on the native input thread. A boundary may be
// reopened by immediate Backspace. Focus changes discard the context.
namespace word {
    void clear();
    bool append(unsigned key, bool upper, bool literal = false);
    bool erase();
    void finish(bool allowMacros);
    std::wstring surface();
    bool empty();
    void skipSpelling();
}
