#pragma once

#include <wx/string.h>
#include <string>

namespace lp {

/// UTF-8 std::string → wxString（安全转换，不依赖系统 locale）
inline wxString u8towx(const std::string& utf8) {
    return wxString::FromUTF8(utf8);
}

/// wxString → UTF-8 std::string（安全转换，不依赖系统 locale）
inline std::string wx2u8(const wxString& ws) {
    return ws.ToUTF8();
}

} // namespace lp
