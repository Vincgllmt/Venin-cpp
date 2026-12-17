#pragma once

#include <string>
#include <string_view>

namespace venin {

// Windows parle en UTF-16 (wchar_t), le reste du programme en UTF-8.
std::string to_utf8(std::wstring_view text);
std::wstring to_wide(std::string_view text);

// Comparaison sans tenir compte de la casse ("yakuzakiwami2.EXE" == "YakuzaKiwami2.exe").
bool iequals(std::string_view a, std::string_view b);

}  // namespace venin
