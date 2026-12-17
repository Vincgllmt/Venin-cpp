#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace venin {

class Process;

// "0x1F00", "1F00" -> valeur hexadécimale. nullopt si le texte n'est pas un nombre hexa complet.
std::optional<std::uintptr_t> parse_hex(std::string_view text);

// Résout une adresse écrite comme dans les notes de Venin :
//   "0x7FF6A0001000"            adresse absolue (hexa)
//   "YakuzaKiwami2.exe+0x45D190" base du module + décalage
//   "exe+45D190"                "exe" = module principal du processus
//   "kernel32.dll"              base du module
std::optional<std::uintptr_t> resolve_address(const Process& process, std::string_view expr);

}  // namespace venin
