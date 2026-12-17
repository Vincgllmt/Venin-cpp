// Venin - interface en ligne de commande.
// Provisoire : servira à tester le cœur en attendant l'interface Dear ImGui.

#include "venin/core/Address.hpp"
#include "venin/core/Process.hpp"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <exception>
#include <format>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

using namespace venin;

namespace {

template <class... Args>
void print(std::format_string<Args...> fmt, Args&&... args) {
    std::cout << std::format(fmt, std::forward<Args>(args)...);
}

std::string lower(std::string_view s) {
    std::string out(s);
    std::ranges::transform(out, out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

bool is_number(std::string_view s) {
    return !s.empty() && std::ranges::all_of(s, [](unsigned char c) { return std::isdigit(c) != 0; });
}

// "1234" = PID, sinon nom d'exécutable.
Process open_target(std::string_view target) {
    if (is_number(target)) {
        return Process::open(static_cast<DWORD>(std::stoul(std::string(target))));
    }
    return Process::open(target);
}

std::uintptr_t require_address(const Process& process, std::string_view expr) {
    const auto addr = resolve_address(process, expr);
    if (!addr) {
        throw std::runtime_error(std::format("Adresse invalide : {}", expr));
    }
    return *addr;
}

double mib(std::size_t bytes) {
    return static_cast<double>(bytes) / (1024.0 * 1024.0);
}

void usage() {
    print(
        "Venin {} - trainer pour jeux solo\n"
        "\n"
        "  venin list [filtre]                 processus en cours\n"
        "  venin info <pid|nom>                module principal et résumé de la mémoire\n"
        "  venin modules <pid|nom>             modules chargés (exe, dll)\n"
        "  venin read <pid|nom> <adr> [type]   lit une valeur\n"
        "\n"
        "  <adr>  : 0x7FF6A0001000 | YakuzaKiwami2.exe+0x45D190 | exe+45D190\n"
        "  [type] : i32 (défaut), u32, i64, u64, f32, f64, bytes:N\n",
        VENIN_VERSION);
}

void cmd_list(std::string_view filter) {
    auto procs = list_processes();
    std::ranges::sort(procs, {}, [](const ProcessInfo& p) { return lower(p.name); });
    const std::string needle = lower(filter);
    for (const ProcessInfo& p : procs) {
        if (needle.empty() || lower(p.name).find(needle) != std::string::npos) {
            print("{:>7}  {}\n", p.pid, p.name);
        }
    }
}

void cmd_info(std::string_view target) {
    const Process process = open_target(target);
    print("Processus : {} (PID {})\n", process.name(), process.pid());

    if (const auto main = process.main_module()) {
        print("Module    : 0x{:X} - 0x{:X} ({:.1f} Mio)\n", main->base, main->base + main->size, mib(main->size));
    }

    std::size_t total = 0, readable = 0, writable = 0, executable = 0;
    const auto regions = process.regions();
    for (const Region& r : regions) {
        total += r.size;
        if (r.readable()) readable += r.size;
        if (r.writable()) writable += r.size;
        if (r.executable()) executable += r.size;
    }
    print("Mémoire   : {} régions, {:.1f} Mio engagés\n", regions.size(), mib(total));
    print("            {:.1f} Mio lisibles, {:.1f} Mio inscriptibles, {:.1f} Mio exécutables\n",
          mib(readable), mib(writable), mib(executable));
}

void cmd_modules(std::string_view target) {
    const Process process = open_target(target);
    for (const ModuleInfo& m : process.modules()) {
        print("0x{:016X}  {:>9.1f} Kio  {}\n", m.base, static_cast<double>(m.size) / 1024.0, m.name);
    }
}

template <class T>
void show_value(const Process& process, std::uintptr_t addr) {
    const auto value = process.read<T>(addr);
    if (!value) {
        throw std::runtime_error(std::format("Lecture impossible à 0x{:X}", addr));
    }
    if constexpr (std::is_integral_v<T>) {
        print("0x{:X} = {} (0x{:X})\n", addr, *value, static_cast<std::make_unsigned_t<T>>(*value));
    } else {
        print("0x{:X} = {}\n", addr, *value);
    }
}

void show_bytes(const Process& process, std::uintptr_t addr, std::size_t count) {
    std::vector<std::byte> data(count);
    if (!process.read_bytes(addr, data)) {
        throw std::runtime_error(std::format("Lecture impossible à 0x{:X} ({} octets)", addr, count));
    }
    for (std::size_t i = 0; i < data.size(); ++i) {
        if (i % 16 == 0) {
            print("{}0x{:X} ", i == 0 ? "" : "\n", addr + i);
        }
        print(" {:02X}", static_cast<unsigned>(data[i]));
    }
    print("\n");
}

void cmd_read(std::string_view target, std::string_view addr_expr, std::string_view type) {
    const Process process = open_target(target);
    const std::uintptr_t addr = require_address(process, addr_expr);

    if (type == "i32") show_value<std::int32_t>(process, addr);
    else if (type == "u32") show_value<std::uint32_t>(process, addr);
    else if (type == "i64") show_value<std::int64_t>(process, addr);
    else if (type == "u64") show_value<std::uint64_t>(process, addr);
    else if (type == "f32") show_value<float>(process, addr);
    else if (type == "f64") show_value<double>(process, addr);
    else if (type.starts_with("bytes:") && is_number(type.substr(6))) {
        const std::size_t count = std::stoul(std::string(type.substr(6)));
        if (count == 0 || count > 4096) {
            throw std::runtime_error("bytes:N attend 1 <= N <= 4096");
        }
        show_bytes(process, addr, count);
    } else {
        throw std::runtime_error(std::format("Type inconnu : {}", type));
    }
}

}  // namespace

int main(int argc, char** argv) {
    ::SetConsoleOutputCP(CP_UTF8);
    const std::vector<std::string_view> args(argv + 1, argv + argc);

    try {
        if (args.empty() || args[0] == "help" || args[0] == "aide" || args[0] == "-h" || args[0] == "--help") {
            usage();
        } else if (args[0] == "list") {
            cmd_list(args.size() > 1 ? args[1] : "");
        } else if (args[0] == "info" && args.size() == 2) {
            cmd_info(args[1]);
        } else if (args[0] == "modules" && args.size() == 2) {
            cmd_modules(args[1]);
        } else if (args[0] == "read" && (args.size() == 3 || args.size() == 4)) {
            cmd_read(args[1], args[2], args.size() == 4 ? args[3] : "i32");
        } else {
            usage();
            return 2;
        }
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << '\n';
        return 1;
    }
    return 0;
}
