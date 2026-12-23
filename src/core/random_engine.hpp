#pragma once

#include <cstdint>
#include <random>

#include "core/range.hpp"

namespace cev {

// 无偏的均匀随机整数生成器。范围校验由 resolve_range 负责。
class RandomEngine {
public:
    // 使用系统熵源、时钟和对象地址混合播种。
    RandomEngine();

    // 显式种子，便于单元测试或复现实验。
    explicit RandomEngine(std::uint64_t seed);

    // 返回 [range.lower, range.upper] 内的均匀随机整数。
    // 调用方必须保证 range.lower <= range.upper。
    std::int64_t next(const ResolvedRange& range);

private:
    std::mt19937_64 generator_;
};

}  // namespace cev
