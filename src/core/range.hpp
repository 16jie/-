#pragma once

#include <cstdint>

namespace cev {

// 用户输入的整数范围；include_lower / include_upper 表示该端点是否取等。
struct IntegerRange {
    std::int64_t lower = 0;
    std::int64_t upper = 0;
    bool include_lower = true;
    bool include_upper = true;
};

enum class RangeStatus {
    Ok,
    LowerAboveUpper,
    Empty,
};

struct ResolvedRange {
    std::int64_t lower = 0;
    std::int64_t upper = 0;
};

struct RangeResolution {
    RangeStatus status = RangeStatus::Ok;
    ResolvedRange range{};
};

// 根据包含/排除规则把原始范围转换为实际可选的最小、最大整数。
// 使用 int64 的极值测试过，排除端点时不会发生整数溢出。
RangeResolution resolve_range(const IntegerRange& input) noexcept;

}  // namespace cev
