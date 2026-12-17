#include "venin/core/Error.hpp"

#include "venin/core/Text.hpp"

#include <format>

namespace venin {

std::string system_message(DWORD code) {
    wchar_t* buffer = nullptr;
    const DWORD len = ::FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, code, 0, reinterpret_cast<wchar_t*>(&buffer), 0, nullptr);
    if (len == 0 || buffer == nullptr) {
        return "erreur inconnue";
    }
    std::wstring text(buffer, len);
    ::LocalFree(buffer);
    while (!text.empty() && (text.back() == L'\r' || text.back() == L'\n' || text.back() == L' ' ||
                             text.back() == L'.')) {
        text.pop_back();
    }
    return to_utf8(text);
}

WinError::WinError(std::string_view what, DWORD code)
    : std::runtime_error(std::format("{} (erreur {} : {})", what, code, system_message(code))),
      code_(code) {}

}  // namespace venin
