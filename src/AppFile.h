// Telex++ · Cong Vinh Hoang · GPL-3.0-only
#pragma once
#include <string>

namespace appfile {
    // Empty means that the input could not be verified as a local Windows app.
    std::wstring name(const std::wstring &path);
}
