// Tests du cœur : Venin s'ouvre lui-même comme cible, ce qui évite de dépendre d'un jeu.
// Volontairement sans bibliothèque ; à remplacer par Catch2 ou GoogleTest quand les tests grossiront.

#include "venin/core/Address.hpp"
#include "venin/core/Error.hpp"
#include "venin/core/Handle.hpp"
#include "venin/core/Process.hpp"
#include "venin/core/Text.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <utility>

namespace {

int g_checks = 0;
int g_failures = 0;

#define CHECK(expr)                                                                   \
    do {                                                                              \
        ++g_checks;                                                                   \
        if (!(expr)) {                                                                \
            ++g_failures;                                                             \
            std::fprintf(stderr, "ÉCHEC %s:%d : %s\n", __FILE__, __LINE__, #expr);    \
        }                                                                             \
    } while (0)

// volatile : le compilateur doit relire la vraie mémoire après WriteProcessMemory.
volatile std::int32_t g_health = 45000;

std::uintptr_t address_of_health() {
    return reinterpret_cast<std::uintptr_t>(&g_health);
}

void test_handle() {
    venin::Handle a{::CreateEventW(nullptr, TRUE, FALSE, nullptr)};
    CHECK(static_cast<bool>(a));
    venin::Handle b = std::move(a);
    CHECK(!a);
    CHECK(static_cast<bool>(b));
    CHECK(!venin::Handle{INVALID_HANDLE_VALUE});
}

void test_text() {
    CHECK(venin::iequals("YakuzaKiwami2.EXE", "yakuzakiwami2.exe"));
    CHECK(!venin::iequals("a.exe", "b.exe"));
    CHECK(venin::to_utf8(venin::to_wide("vie élevée")) == "vie élevée");
}

void test_parse_hex() {
    CHECK(venin::parse_hex("0x45D190") == 0x45D190u);
    CHECK(venin::parse_hex("45d190") == 0x45D190u);
    CHECK(!venin::parse_hex(""));
    CHECK(!venin::parse_hex("0x"));
    CHECK(!venin::parse_hex("12G4"));
}

void test_process() {
    const auto procs = venin::list_processes();
    const DWORD self_pid = ::GetCurrentProcessId();
    CHECK(std::ranges::any_of(procs, [&](const auto& p) { return p.pid == self_pid; }));

    const venin::Process self = venin::Process::open(self_pid);
    CHECK(self.pid() == self_pid);
    CHECK(venin::iequals(self.name(), "venin_tests.exe"));
    CHECK(self.is_running());

    // Lecture / écriture, comme sur la vie d'un personnage.
    CHECK(self.read<std::int32_t>(address_of_health()) == 45000);
    CHECK(self.write<std::int32_t>(address_of_health(), 40578));
    CHECK(g_health == 40578);
    CHECK(!self.read<std::int32_t>(0));  // page nulle : jamais lisible

    // Régions : la variable est dans une région engagée et inscriptible.
    const auto regions = self.regions();
    const auto region = std::ranges::find_if(regions, [](const auto& r) { return r.contains(address_of_health()); });
    CHECK(region != regions.end());
    CHECK(region != regions.end() && region->readable() && region->writable());

    // Modules et adresses "module+décalage".
    const auto main = self.main_module();
    CHECK(main.has_value());
    if (main) {
        CHECK(main->contains(address_of_health()));
        CHECK(venin::resolve_address(self, "exe") == main->base);
        CHECK(venin::resolve_address(self, "exe+0x10") == main->base + 0x10);
        CHECK(venin::resolve_address(self, "VENIN_TESTS.exe + 10") == main->base + 0x10);
    }
    CHECK(self.module("kernel32.dll").has_value());
    CHECK(venin::resolve_address(self, "0x1234") == 0x1234u);
    CHECK(!venin::resolve_address(self, "existe_pas.dll+0x10"));
    CHECK(!venin::resolve_address(self, "exe+zz"));
}

void test_errors() {
    bool thrown = false;
    try {
        (void)venin::Process::open("ce_processus_n_existe_pas.exe");
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);

    thrown = false;
    try {
        (void)venin::Process::open(DWORD{0});  // PID 0 = processus inactif du système, refusé
    } catch (const venin::WinError& e) {
        thrown = e.code() != 0;
    }
    CHECK(thrown);
}

}  // namespace

int main() {
    ::SetConsoleOutputCP(CP_UTF8);
    test_handle();
    test_text();
    test_parse_hex();
    test_process();
    test_errors();

    if (g_failures == 0) {
        std::printf("OK : %d vérifications\n", g_checks);
        return 0;
    }
    std::printf("%d échec(s) sur %d vérifications\n", g_failures, g_checks);
    return 1;
}
