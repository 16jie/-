#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace cev {

// 把文本解析为 64 位有符号十进制整数。
// - 忽略首尾 ASCII 空白字符；
// - 接受可选的 '+' 或 '-' 符号；
// - 拒绝空串、非法字符、小数以及溢出值。
std::optional<std::int64_t> parse_integer(std::string_view text) noexcept;

}  // namespace cev
