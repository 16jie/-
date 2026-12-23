#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "cev/version.hpp"
#include "cli/command_line.hpp"
#include "core/integer.hpp"
#include "core/random_engine.hpp"
#include "core/range.hpp"

namespace {

int failures = 0;

void expect(bool condition, const char* expression, int line) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL line " << line << ": " << expression << '\n';
    }
}

#define EXPECT(expression) expect((expression), #expression, __LINE__)

void expect_parse(std::string_view text, std::int64_t expected, int line) {
    const auto actual = cev::parse_integer(text);
    if (!actual.has_value() || *actual != expected) {
        ++failures;
        std::cerr << "FAIL line " << line << ": parse_integer(\"" << text << "\") == " << expected
                  << '\n';
    }
}

void expect_parse_fail(std::string_view text, int line) {
    const auto actual = cev::parse_integer(text);
    if (actual.has_value()) {
        ++failures;
        std::cerr << "FAIL line " << line << ": parse_integer(\"" << text << "\") should fail, got "
                  << *actual << '\n';
    }
}

void test_integer_parser() {
    expect_parse("42", 42, __LINE__);
    expect_parse("0", 0, __LINE__);
    expect_parse("-0", 0, __LINE__);
    expect_parse("+7", 7, __LINE__);
    expect_parse("0007", 7, __LINE__);
    expect_parse("  -42\t\r\n", -42, __LINE__);
    expect_parse("9223372036854775807", std::numeric_limits<std::int64_t>::max(), __LINE__);
    expect_parse("-9223372036854775808", std::numeric_limits<std::int64_t>::min(), __LINE__);

    expect_parse_fail("", __LINE__);
    expect_parse_fail("   ", __LINE__);
    expect_parse_fail("+", __LINE__);
    expect_parse_fail("-", __LINE__);
    expect_parse_fail("+-1", __LINE__);
    expect_parse_fail("++1", __LINE__);
    expect_parse_fail("--1", __LINE__);
    expect_parse_fail("1.0", __LINE__);
    expect_parse_fail("12x", __LINE__);
    expect_parse_fail("1 2", __LINE__);
    expect_parse_fail("0x10", __LINE__);
    expect_parse_fail("9223372036854775808", __LINE__);
    expect_parse_fail("-9223372036854775809", __LINE__);
    expect_parse_fail("１２", __LINE__);
}

void check_range(const cev::IntegerRange& input, cev::RangeStatus expected_status,
                 std::int64_t expected_lower, std::int64_t expected_upper, int line) {
    const auto actual = cev::resolve_range(input);
    if (actual.status != expected_status ||
        (expected_status == cev::RangeStatus::Ok &&
         (actual.range.lower != expected_lower || actual.range.upper != expected_upper))) {
        ++failures;
        std::cerr << "FAIL line " << line << ": resolve_range(" << input.lower << ", " << input.upper
                  << ", " << input.include_lower << ", " << input.include_upper << ")\n";
    }
}

void test_range_resolution() {
    using cev::RangeStatus;
    const std::int64_t min = std::numeric_limits<std::int64_t>::min();
    const std::int64_t max = std::numeric_limits<std::int64_t>::max();

    check_range({1, 6, true, true}, RangeStatus::Ok, 1, 6, __LINE__);
    check_range({-10, 10, false, true}, RangeStatus::Ok, -9, 10, __LINE__);
    check_range({-10, 10, true, false}, RangeStatus::Ok, -10, 9, __LINE__);
    check_range({-10, 10, false, false}, RangeStatus::Ok, -9, 9, __LINE__);
    check_range({5, 5, true, true}, RangeStatus::Ok, 5, 5, __LINE__);
    check_range({5, 5, false, true}, RangeStatus::Empty, 0, 0, __LINE__);
    check_range({5, 5, true, false}, RangeStatus::Empty, 0, 0, __LINE__);
    check_range({5, 5, false, false}, RangeStatus::Empty, 0, 0, __LINE__);
    check_range({6, 1, true, true}, RangeStatus::LowerAboveUpper, 0, 0, __LINE__);
    check_range({6, 1, false, false}, RangeStatus::LowerAboveUpper, 0, 0, __LINE__);

    // 极值附近不能因为 +1 / -1 而溢出。
    check_range({max, max, true, true}, RangeStatus::Ok, max, max, __LINE__);
    check_range({max, max, false, true}, RangeStatus::Empty, 0, 0, __LINE__);
    check_range({max, max, true, false}, RangeStatus::Empty, 0, 0, __LINE__);
    check_range({min, min, true, true}, RangeStatus::Ok, min, min, __LINE__);
    check_range({min, min, true, false}, RangeStatus::Empty, 0, 0, __LINE__);
    check_range({max - 1, max, true, false}, RangeStatus::Ok, max - 1, max - 1, __LINE__);
    check_range({min, min + 1, false, true}, RangeStatus::Ok, min + 1, min + 1, __LINE__);
    check_range({min, max, false, false}, RangeStatus::Ok, min + 1, max - 1, __LINE__);
    check_range({min, max, true, true}, RangeStatus::Ok, min, max, __LINE__);
}

void test_random_engine() {
    using cev::RandomEngine;
    using cev::ResolvedRange;

    // 相同种子应当产生相同的序列。
    {
        RandomEngine first(0xC0FFEEULL);
        RandomEngine second(0xC0FFEEULL);
        const ResolvedRange range{1, 6};
        for (int i = 0; i < 200; ++i) {
            EXPECT(first.next(range) == second.next(range));
        }
    }

    // 所有样本都必须落在指定闭区间内。
    {
        struct Case {
            std::int64_t lower;
            std::int64_t upper;
        };
        const std::vector<Case> cases{
            {1, 6},
            {-10, 10},
            {0, 0},
            {-5, -5},
            {std::numeric_limits<std::int64_t>::min(), std::numeric_limits<std::int64_t>::max()},
            {std::numeric_limits<std::int64_t>::max() - 100, std::numeric_limits<std::int64_t>::max()},
            {std::numeric_limits<std::int64_t>::min(), std::numeric_limits<std::int64_t>::min() + 100},
        };
        for (const Case& item : cases) {
            RandomEngine engine(123456789ULL);
            for (int i = 0; i < 2000; ++i) {
                const std::int64_t value = engine.next({item.lower, item.upper});
                EXPECT(value >= item.lower && value <= item.upper);
            }
        }
    }

    // 小范围的两端都应该被抽到，并且固定范围永远返回同一个值。
    {
        RandomEngine engine(2026ULL);
        bool saw_lower = false;
        bool saw_upper = false;
        for (int i = 0; i < 2000; ++i) {
            const std::int64_t value = engine.next({1, 6});
            saw_lower = saw_lower || value == 1;
            saw_upper = saw_upper || value == 6;
        }
        EXPECT(saw_lower);
        EXPECT(saw_upper);

        for (int i = 0; i < 100; ++i) {
            EXPECT(engine.next({7, 7}) == 7);
        }
    }
}

void test_command_line() {
    using cev::CliAction;
    using Args = std::vector<std::string_view>;

    {
        const auto options = cev::parse_command_line(Args{"1", "6"});
        EXPECT(options.action == CliAction::RunRange);
        EXPECT(options.lower == 1);
        EXPECT(options.upper == 6);
        EXPECT(options.include_lower);
        EXPECT(options.include_upper);
    }
    {
        const auto options = cev::parse_command_line(Args{"--exclude-lower", "-10", "10"});
        EXPECT(options.action == CliAction::RunRange);
        EXPECT(options.lower == -10);
        EXPECT(options.upper == 10);
        EXPECT(!options.include_lower);
        EXPECT(options.include_upper);
    }
    {
        const auto options = cev::parse_command_line(Args{"0", "100", "--exclude-upper"});
        EXPECT(options.action == CliAction::RunRange);
        EXPECT(options.include_lower);
        EXPECT(!options.include_upper);
    }
    {
        const auto options = cev::parse_command_line(Args{"--exclude-lower", "6", "1", "--exclude-upper"});
        EXPECT(options.action == CliAction::RunRange);
        EXPECT(options.lower == 6);
        EXPECT(options.upper == 1);
        EXPECT(!options.include_lower);
        EXPECT(!options.include_upper);
    }
    {
        const auto options = cev::parse_command_line(Args{"--", "-5", "5"});
        EXPECT(options.action == CliAction::RunRange);
        EXPECT(options.lower == -5);
        EXPECT(options.upper == 5);
    }
    {
        const auto options = cev::parse_command_line(Args{});
        EXPECT(options.action == CliAction::Interactive);
    }
    {
        const auto options = cev::parse_command_line(Args{"-h"});
        EXPECT(options.action == CliAction::ShowHelp);
    }
    {
        const auto options = cev::parse_command_line(Args{"--version"});
        EXPECT(options.action == CliAction::ShowVersion);
    }
    {
        // 帮助优先于其他错误和参数。
        const auto options = cev::parse_command_line(Args{"--bogus", "1", "--help"});
        EXPECT(options.action == CliAction::ShowHelp);
    }
    {
        const auto options = cev::parse_command_line(Args{});
        EXPECT(options.action == CliAction::Interactive);
    }
    {
        const auto options = cev::parse_command_line(Args{"--bogus", "1", "2"});
        EXPECT(options.action == CliAction::Error);
    }
    {
        const auto options = cev::parse_command_line(Args{"1"});
        EXPECT(options.action == CliAction::Error);
    }
    {
        const auto options = cev::parse_command_line(Args{"1", "2", "3"});
        EXPECT(options.action == CliAction::Error);
    }
    {
        const auto options = cev::parse_command_line(Args{"abc", "2"});
        EXPECT(options.action == CliAction::Error);
    }
    {
        const auto options = cev::parse_command_line(Args{"1", "xyz"});
        EXPECT(options.action == CliAction::Error);
    }
    {
        const auto options = cev::parse_command_line(Args{"--exclude-lower"});
        EXPECT(options.action == CliAction::Error);
    }
    {
        const auto options = cev::parse_command_line(Args{"-9223372036854775808", "9223372036854775807"});
        EXPECT(options.action == CliAction::RunRange);
        EXPECT(options.lower == std::numeric_limits<std::int64_t>::min());
        EXPECT(options.upper == std::numeric_limits<std::int64_t>::max());
    }
}

void test_version_text() {
    const std::string text = cev::version_text();
    EXPECT(text.find(cev::version::kAppName) != std::string::npos);
    EXPECT(text.find("v0.1") != std::string::npos);
}

}  // namespace

int main() {
    test_integer_parser();
    test_range_resolution();
    test_random_engine();
    test_command_line();
    test_version_text();

    if (failures != 0) {
        std::cerr << failures << " test(s) failed.\n";
        return 1;
    }
    std::cout << "All tests passed.\n";
    return 0;
}
