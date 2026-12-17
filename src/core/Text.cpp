#include "venin/core/Text.hpp"

#include <windows.h>

namespace venin {

std::string to_utf8(std::wstring_view text) {
    if (text.empty()) {
        return {};
    }
    const int len = static_cast<int>(text.size());
    const int needed = ::WideCharToMultiByte(CP_UTF8, 0, text.data(), len, nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<std::size_t>(needed), '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, text.data(), len, out.data(), needed, nullptr, nullptr);
    return out;
}

std::wstring to_wide(std::string_view text) {
    if (text.empty()) {
        return {};
    }
    const int len = static_cast<int>(text.size());
    const int needed = ::MultiByteToWideChar(CP_UTF8, 0, text.data(), len, nullptr, 0);
    std::wstring out(static_cast<std::size_t>(needed), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, text.data(), len, out.data(), needed);
    return out;
}

bool iequals(std::string_view a, std::string_view b) {
    const std::wstring wa = to_wide(a);
    const std::wstring wb = to_wide(b);
    return ::CompareStringOrdinal(wa.data(), static_cast<int>(wa.size()), wb.data(),
                                  static_cast<int>(wb.size()), TRUE) == CSTR_EQUAL;
}

}  // namespace venin
