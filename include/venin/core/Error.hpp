#pragma once

#include <windows.h>

#include <stdexcept>
#include <string>
#include <string_view>

namespace venin {

// Texte lisible pour un code d'erreur Windows (dans la langue du système).
std::string system_message(DWORD code);

// Exception portant un code GetLastError().
// Passe le code explicitement : n'importe quel appel intermédiaire peut l'écraser.
class WinError : public std::runtime_error {
public:
    WinError(std::string_view what, DWORD code);

    [[nodiscard]] DWORD code() const noexcept { return code_; }

private:
    DWORD code_;
};

}  // namespace venin
