#include "venin/core/Process.hpp"

#include "venin/core/Error.hpp"
#include "venin/core/Text.hpp"

#include <tlhelp32.h>

#include <format>
#include <stdexcept>

namespace venin {

namespace {

// Nom de l'exécutable d'un processus ouvert ("YakuzaKiwami2.exe").
std::string image_name(HANDLE process) {
    std::wstring buffer(32768, L'\0');
    auto size = static_cast<DWORD>(buffer.size());
    if (!::QueryFullProcessImageNameW(process, 0, buffer.data(), &size)) {
        return {};
    }
    buffer.resize(size);
    return to_utf8(std::filesystem::path(buffer).filename().wstring());
}

// Toolhelp peut échouer avec ERROR_BAD_LENGTH si le processus charge un module au même moment :
// on réessaie quelques fois.
Handle snapshot(DWORD flags, DWORD pid) {
    DWORD error = 0;
    for (int attempt = 0; attempt < 5; ++attempt) {
        Handle snap{::CreateToolhelp32Snapshot(flags, pid)};
        if (snap) {
            return snap;
        }
        error = ::GetLastError();
        if (error != ERROR_BAD_LENGTH) {
            break;
        }
    }
    throw WinError("CreateToolhelp32Snapshot", error);
}

}  // namespace

std::vector<ProcessInfo> list_processes() {
    const Handle snap = snapshot(TH32CS_SNAPPROCESS, 0);
    std::vector<ProcessInfo> result;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    for (BOOL ok = ::Process32FirstW(snap.get(), &entry); ok; ok = ::Process32NextW(snap.get(), &entry)) {
        result.push_back({entry.th32ProcessID, to_utf8(entry.szExeFile)});
    }
    return result;
}

Process::Process(Handle handle, DWORD pid, std::string name)
    : handle_(std::move(handle)), pid_(pid), name_(std::move(name)) {}

Process Process::open(DWORD pid, DWORD access) {
    Handle handle{::OpenProcess(access, FALSE, pid)};
    if (!handle) {
        const DWORD error = ::GetLastError();
        throw WinError(std::format("Impossible d'ouvrir le processus {}", pid), error);
    }
    std::string name = image_name(handle.get());
    return Process(std::move(handle), pid, std::move(name));
}

Process Process::open(std::string_view name, DWORD access) {
    for (const ProcessInfo& info : list_processes()) {
        if (iequals(info.name, name)) {
            return open(info.pid, access);
        }
    }
    throw std::runtime_error(std::format("Processus introuvable : {}", name));
}

bool Process::is_running() const {
    return ::WaitForSingleObject(handle_.get(), 0) == WAIT_TIMEOUT;
}

bool Process::read_bytes(std::uintptr_t addr, std::span<std::byte> out) const {
    SIZE_T done = 0;
    return ::ReadProcessMemory(handle_.get(), reinterpret_cast<LPCVOID>(addr), out.data(), out.size(),
                               &done) &&
           done == out.size();
}

bool Process::write_bytes(std::uintptr_t addr, std::span<const std::byte> data) const {
    SIZE_T done = 0;
    return ::WriteProcessMemory(handle_.get(), reinterpret_cast<LPVOID>(addr), data.data(), data.size(),
                                &done) &&
           done == data.size();
}

std::vector<ModuleInfo> Process::modules() const {
    const Handle snap = snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid_);
    std::vector<ModuleInfo> result;
    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    for (BOOL ok = ::Module32FirstW(snap.get(), &entry); ok; ok = ::Module32NextW(snap.get(), &entry)) {
        result.push_back({
            .name = to_utf8(entry.szModule),
            .base = reinterpret_cast<std::uintptr_t>(entry.modBaseAddr),
            .size = entry.modBaseSize,
            .path = std::filesystem::path(entry.szExePath),
        });
    }
    return result;
}

std::optional<ModuleInfo> Process::module(std::string_view name) const {
    for (ModuleInfo& mod : modules()) {
        if (iequals(mod.name, name)) {
            return std::move(mod);
        }
    }
    return std::nullopt;
}

std::vector<Region> Process::regions() const {
    std::vector<Region> result;
    MEMORY_BASIC_INFORMATION mbi{};
    std::uintptr_t addr = 0;
    while (::VirtualQueryEx(handle_.get(), reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) ==
           sizeof(mbi)) {
        const auto base = reinterpret_cast<std::uintptr_t>(mbi.BaseAddress);
        if (mbi.State == MEM_COMMIT) {
            result.push_back({base, mbi.RegionSize, mbi.Protect, mbi.Type});
        }
        const std::uintptr_t next = base + mbi.RegionSize;
        if (next <= addr) {  // fin de l'espace d'adressage (débordement)
            break;
        }
        addr = next;
    }
    return result;
}

}  // namespace venin
