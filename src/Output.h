// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#pragma once
#include "Input.h"

namespace output {
    vector<INPUT> plan(const input::Edit &edit, unsigned delimiter, bool usePaste,
                       bool browser, bool metro, bool shifted);
    bool send(const input::Edit &edit, HWND target, HWND owner, unsigned delimiter,
              bool browser, bool metro, bool shifted);
}
