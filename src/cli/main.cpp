#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "cev/version.hpp"
#include "cli/command_line.hpp"
#include "core/integer.hpp"
#include "core/random_engine.hpp"
#include "core/range.hpp"

#ifdef _WIN32
#include "platform/windows/console_utf8.hpp"
#endif

namespace {

using cev::CliAction;
using cev::CliOptions;
using cev::IntegerRange;
using cev::RangeStatus;

constexpr std::int64_t kDefaultLower = 1;
constexpr std::int64_t kDefaultUpper = 100;

std::string_view trim_ascii(std::string_view text) noexcept {
    auto is_space = [](char ch) {
        return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\f' || ch == '\v';
    };
    while (!text.empty() && is_space(text.front())) {
        text.remove_prefix(1);
    }
    while (!text.empty() && is_space(text.back())) {
        text.remove_suffix(1);
    }
    return text;
}

char ascii_lower(char ch) noexcept {
    return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
}

std::string_view range_status_message(RangeStatus status) noexcept {
    switch (status) {
        case RangeStatus::LowerAboveUpper:
            return "下限不能大于上限。";
        case RangeStatus::Empty:
            return "当前范围内没有可选的整数，请调整上下限或包含选项。";
        case RangeStatus::Ok:
            break;
    }
    return "";
}

std::optional<std::string> read_line(std::string_view prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return std::nullopt;
    }
    return line;
}

std::optional<bool> read_yes_no(std::string_view prompt, bool default_value) {
    for (;;) {
        std::cout << prompt << (default_value ? " [Y/n]：" : " [y/N]：") << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return std::nullopt;
        }

        const std::string_view answer = trim_ascii(line);
        if (answer.empty()) {
            return default_value;
        }

        std::string normalized;
        normalized.reserve(answer.size());
        for (const char ch : answer) {
            normalized.push_back(ascii_lower(ch));
        }

        if (normalized == "y" || normalized == "yes") {
            return true;
        }
        if (normalized == "n" || normalized == "no") {
            return false;
        }
        std::cout << "请输入 y 或 n。\n";
    }
}

std::optional<IntegerRange> prompt_for_range() {
    for (;;) {
        std::int64_t lower = kDefaultLower;
        std::int64_t upper = kDefaultUpper;

        const auto lower_line = read_line("下限 [1]：");
        if (!lower_line.has_value()) {
            return std::nullopt;
        }
        const std::string_view lower_text = trim_ascii(*lower_line);
        if (!lower_text.empty()) {
            const auto parsed = cev::parse_integer(lower_text);
            if (!parsed.has_value()) {
                std::cout << "请输入有效的整数。\n\n";
                continue;
            }
            lower = *parsed;
        }

        const auto upper_line = read_line("上限 [100]：");
        if (!upper_line.has_value()) {
            return std::nullopt;
        }
        const std::string_view upper_text = trim_ascii(*upper_line);
        if (!upper_text.empty()) {
            const auto parsed = cev::parse_integer(upper_text);
            if (!parsed.has_value()) {
                std::cout << "请输入有效的整数。\n\n";
                continue;
            }
            upper = *parsed;
        }

        const auto include_lower = read_yes_no("包含下限（取等）？", true);
        if (!include_lower.has_value()) {
            return std::nullopt;
        }
        const auto include_upper = read_yes_no("包含上限（取等）？", true);
        if (!include_upper.has_value()) {
            return std::nullopt;
        }

        const IntegerRange range{lower, upper, *include_lower, *include_upper};
        const auto resolution = cev::resolve_range(range);
        if (resolution.status == RangeStatus::Ok) {
            return range;
        }

        std::cout << "范围无效：" << range_status_message(resolution.status) << "\n";
        std::cout << "请重新输入。\n\n";
    }
}

int run_range(const CliOptions& options) {
    const IntegerRange range{
        options.lower,
        options.upper,
        options.include_lower,
        options.include_upper,
    };
    const auto resolution = cev::resolve_range(range);
    if (resolution.status != RangeStatus::Ok) {
        std::cerr << "错误：" << range_status_message(resolution.status) << '\n';
        return 2;
    }

    cev::RandomEngine engine;
    std::cout << engine.next(resolution.range) << '\n';
    return 0;
}

int run_interactive() {
    std::cout << cev::version_text() << '\n';
    std::cout << "输入整数范围，直接回车使用括号中的默认值。\n\n";

    const auto range = prompt_for_range();
    if (!range.has_value()) {
        std::cerr << "\n输入已结束，操作取消。\n";
        return 2;
    }

    // prompt_for_range 只返回已确认有效的范围，这里仍再次解析以保持流程清晰。
    const auto resolution = cev::resolve_range(*range);
    if (resolution.status != RangeStatus::Ok) {
        std::cerr << "错误：" << range_status_message(resolution.status) << '\n';
        return 2;
    }

    cev::RandomEngine engine;
    std::cout << engine.next(resolution.range) << '\n';
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    const cev::platform::windows::Utf8ConsoleGuard console_guard;
#else
    (void)argc;
    (void)argv;
#endif

    std::vector<std::string_view> args;
    if (argc > 1) {
        args.reserve(static_cast<std::size_t>(argc - 1));
        for (int i = 1; i < argc; ++i) {
            args.emplace_back(argv[i]);
        }
    }

    const CliOptions options = cev::parse_command_line(args);
    switch (options.action) {
        case CliAction::ShowHelp:
            std::cout << cev::help_text();
            return 0;
        case CliAction::ShowVersion:
            std::cout << cev::version_text() << '\n';
            return 0;
        case CliAction::RunRange:
            return run_range(options);
        case CliAction::Interactive:
            return run_interactive();
        case CliAction::Error:
            std::cerr << "错误：" << options.error << '\n';
            std::cerr << "运行 cev --help 查看用法。\n";
            return 2;
    }

    return 2;
}
