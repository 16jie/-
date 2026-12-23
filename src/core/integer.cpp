#include "core/integer.hpp"

#include <charconv>
#include <system_error>

namespace cev {
namespace {

constexpr bool is_ascii_space(char ch) noexcept {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\f' || ch == '\v';
}

constexpr bool is_ascii_digit(char ch) noexcept {
    return ch >= '0' && ch <= '9';
}

}  // namespace

std::optional<std::int64_t> parse_integer(std::string_view text) noexcept {
    while (!text.empty() && is_ascii_space(text.front())) {
        text.remove_prefix(1);
    }
    while (!text.empty() && is_ascii_space(text.back())) {
        text.remove_suffix(1);
    }

    if (text.empty()) {
        return std::nullopt;
    }

    // std::from_chars 不接受前导 '+'，这里单独处理；但不能让 "+-1" 通过。
    if (text.front() == '+') {
        text.remove_prefix(1);
        if (text.empty() || text.front() == '+' || text.front() == '-' || !is_ascii_digit(text.front())) {
            return std::nullopt;
        }
    }

    std::int64_t value = 0;
    const char* const first = text.data();
    const char* const last = first + text.size();
    const auto result = std::from_chars(first, last, value, 10);
    if (result.ec != std::errc{} || result.ptr != last) {
        return std::nullopt;
    }
    return value;
}

}  // namespace cev
