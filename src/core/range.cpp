#include "core/range.hpp"

#include <limits>

namespace cev {

RangeResolution resolve_range(const IntegerRange& input) noexcept {
    if (input.lower > input.upper) {
        return {RangeStatus::LowerAboveUpper, {}};
    }

    ResolvedRange resolved{input.lower, input.upper};

    if (!input.include_lower) {
        if (resolved.lower == std::numeric_limits<std::int64_t>::max()) {
            return {RangeStatus::Empty, {}};
        }
        ++resolved.lower;
    }

    if (!input.include_upper) {
        if (resolved.upper == std::numeric_limits<std::int64_t>::min()) {
            return {RangeStatus::Empty, {}};
        }
        --resolved.upper;
    }

    if (resolved.lower > resolved.upper) {
        return {RangeStatus::Empty, {}};
    }

    return {RangeStatus::Ok, resolved};
}

}  // namespace cev
