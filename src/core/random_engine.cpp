#include "core/random_engine.hpp"

#include <array>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <random>

namespace cev {
namespace {

constexpr std::uint64_t splitmix64(std::uint64_t& state) noexcept {
    std::uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30U)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27U)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31U);
}

std::uint64_t collect_entropy() noexcept {
    std::uint64_t seed = 0;

    // random_device 在个别平台上可能抛异常或退化为确定性实现，
    // 所以它只是熵源之一，不是唯一来源。
    try {
        std::random_device device;
        seed ^= (static_cast<std::uint64_t>(device()) << 32U) ^ static_cast<std::uint64_t>(device());
    } catch (...) {
        // 忽略：后面还有时钟和地址熵。
    }

    try {
        const auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        seed ^= static_cast<std::uint64_t>(now);
    } catch (...) {
        // 理论上 time_since_epoch 不会抛异常，保留防御式写法。
    }

    seed ^= static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(&seed));
    return seed;
}

}  // namespace

RandomEngine::RandomEngine() {
    const std::uint64_t seed = collect_entropy();
    std::array<std::uint32_t, 2> words{
        static_cast<std::uint32_t>(seed & 0xFFFFFFFFULL),
        static_cast<std::uint32_t>(seed >> 32U),
    };
    std::seed_seq sequence(words.begin(), words.end());
    generator_.seed(sequence);
}

RandomEngine::RandomEngine(std::uint64_t seed) {
    // 用 splitmix64 打散种子，避免种子值相近时初始序列也相近。
    std::uint64_t state = seed;
    std::array<std::uint32_t, 4> words{
        static_cast<std::uint32_t>(splitmix64(state)),
        static_cast<std::uint32_t>(splitmix64(state)),
        static_cast<std::uint32_t>(splitmix64(state)),
        static_cast<std::uint32_t>(splitmix64(state)),
    };
    std::seed_seq sequence(words.begin(), words.end());
    generator_.seed(sequence);
}

std::int64_t RandomEngine::next(const ResolvedRange& range) {
    assert(range.lower <= range.upper);
    // 标准库要求 uniform_int_distribution 对闭区间给出均匀分布，
    // 并且必须正确处理整个 int64 范围。
    std::uniform_int_distribution<std::int64_t> distribution(range.lower, range.upper);
    return distribution(generator_);
}

}  // namespace cev
