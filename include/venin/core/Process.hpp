#pragma once

#include "venin/core/Handle.hpp"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace venin {

struct ProcessInfo {
    DWORD pid = 0;
    std::string name;
};

struct ModuleInfo {
    std::string name;
    std::uintptr_t base = 0;
    std::size_t size = 0;
    std::filesystem::path path;

    [[nodiscard]] bool contains(std::uintptr_t addr) const noexcept {
        return addr >= base && addr - base < size;
    }
};

// Une région de mémoire réservée et engagée (MEM_COMMIT) du processus.
struct Region {
    std::uintptr_t base = 0;
    std::size_t size = 0;
    DWORD protect = 0;  // PAGE_READWRITE, PAGE_EXECUTE_READ...
    DWORD type = 0;     // MEM_IMAGE, MEM_PRIVATE, MEM_MAPPED

    [[nodiscard]] bool readable() const noexcept {
        return protect != 0 && (protect & (PAGE_NOACCESS | PAGE_GUARD)) == 0;
    }
    [[nodiscard]] bool writable() const noexcept {
        return (protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE |
                           PAGE_EXECUTE_WRITECOPY)) != 0;
    }
    [[nodiscard]] bool executable() const noexcept {
        return (protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE |
                           PAGE_EXECUTE_WRITECOPY)) != 0;
    }
    [[nodiscard]] bool contains(std::uintptr_t addr) const noexcept {
        return addr >= base && addr - base < size;
    }
};

// Tous les processus en cours (sans les ouvrir).
std::vector<ProcessInfo> list_processes();

// Un processus ouvert, en lecture/écriture mémoire. Le handle se ferme à la destruction.
class Process {
public:
    static constexpr DWORD kDefaultAccess = PROCESS_VM_READ | PROCESS_VM_WRITE |
                                            PROCESS_VM_OPERATION |
                                            PROCESS_QUERY_INFORMATION | SYNCHRONIZE;

    // Lèvent WinError (ou std::runtime_error si le nom est introuvable).
    static Process open(DWORD pid, DWORD access = kDefaultAccess);
    static Process open(std::string_view name, DWORD access = kDefaultAccess);

    [[nodiscard]] DWORD pid() const noexcept { return pid_; }
    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    [[nodiscard]] HANDLE native_handle() const noexcept { return handle_.get(); }
    [[nodiscard]] bool is_running() const;

    // Lecture/écriture brutes : true seulement si TOUS les octets ont été transférés.
    // L'écriture ne touche pas aux protections : pour patcher du code, ce sera le rôle du Patcher.
    bool read_bytes(std::uintptr_t addr, std::span<std::byte> out) const;
    bool write_bytes(std::uintptr_t addr, std::span<const std::byte> data) const;

    template <class T>
        requires std::is_trivially_copyable_v<T>
    [[nodiscard]] std::optional<T> read(std::uintptr_t addr) const {
        T value{};
        if (!read_bytes(addr, std::as_writable_bytes(std::span{&value, 1}))) {
            return std::nullopt;
        }
        return value;
    }

    template <class T>
        requires std::is_trivially_copyable_v<T>
    bool write(std::uintptr_t addr, const T& value) const {
        return write_bytes(addr, std::as_bytes(std::span{&value, 1}));
    }

    [[nodiscard]] std::vector<ModuleInfo> modules() const;
    [[nodiscard]] std::optional<ModuleInfo> module(std::string_view name) const;
    [[nodiscard]] std::optional<ModuleInfo> main_module() const { return module(name_); }

    // Régions engagées (MEM_COMMIT), dans l'ordre des adresses.
    [[nodiscard]] std::vector<Region> regions() const;

private:
    Process(Handle handle, DWORD pid, std::string name);

    Handle handle_;
    DWORD pid_ = 0;
    std::string name_;
};

}  // namespace venin
