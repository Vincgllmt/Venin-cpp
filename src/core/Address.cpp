#include "venin/core/Address.hpp"

#include "venin/core/Process.hpp"
#include "venin/core/Text.hpp"

#include <charconv>

namespace venin {

namespace {

std::string_view trim(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) {
        s.remove_prefix(1);
    }
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) {
        s.remove_suffix(1);
    }
    return s;
}

std::optional<ModuleInfo> find_module(const Process& process, std::string_view name) {
    if (iequals(name, "exe")) {
        return process.main_module();
    }
    return process.module(name);
}

}  // namespace

std::optional<std::uintptr_t> parse_hex(std::string_view text) {
    text = trim(text);
    if (text.starts_with("0x") || text.starts_with("0X")) {
        text.remove_prefix(2);
    }
    if (text.empty()) {
        return std::nullopt;
    }
    std::uintptr_t value = 0;
    const char* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(text.data(), end, value, 16);
    if (ec != std::errc{} || ptr != end) {
        return std::nullopt;
    }
    return value;
}

std::optional<std::uintptr_t> resolve_address(const Process& process, std::string_view expr) {
    expr = trim(expr);

    if (const auto plus = expr.rfind('+'); plus != std::string_view::npos) {
        const auto mod = find_module(process, trim(expr.substr(0, plus)));
        const auto offset = parse_hex(expr.substr(plus + 1));
        if (!mod || !offset) {
            return std::nullopt;
        }
        return mod->base + *offset;
    }

    if (const auto value = parse_hex(expr)) {
        return value;
    }
    if (const auto mod = find_module(process, expr)) {
        return mod->base;
    }
    return std::nullopt;
}

}  // namespace venin
