#pragma once

#include <windows.h>

#include <utility>

namespace venin {

// Possède un HANDLE Windows et le ferme tout seul (RAII).
// Non copiable (un seul propriétaire), mais déplaçable.
class Handle {
public:
    Handle() noexcept = default;
    explicit Handle(HANDLE h) noexcept : h_(h) {}
    ~Handle() { reset(); }

    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;

    Handle(Handle&& other) noexcept : h_(std::exchange(other.h_, nullptr)) {}
    Handle& operator=(Handle&& other) noexcept {
        if (this != &other) {
            reset();
            h_ = std::exchange(other.h_, nullptr);
        }
        return *this;
    }

    [[nodiscard]] HANDLE get() const noexcept { return h_; }

    // Certaines fonctions renvoient nullptr en cas d'échec, d'autres INVALID_HANDLE_VALUE.
    [[nodiscard]] explicit operator bool() const noexcept {
        return h_ != nullptr && h_ != INVALID_HANDLE_VALUE;
    }

    void reset(HANDLE h = nullptr) noexcept {
        if (*this) {
            ::CloseHandle(h_);
        }
        h_ = h;
    }

private:
    HANDLE h_ = nullptr;
};

}  // namespace venin
