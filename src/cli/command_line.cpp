#include "cli/command_line.hpp"

#include <string>
#include <utility>

#include "cev/version.hpp"
#include "core/integer.hpp"

namespace cev {
namespace {

bool is_negative_number_candidate(std::string_view arg) noexcept {
    return arg.size() > 1 && arg.front() == '-' && arg[1] >= '0' && arg[1] <= '9';
}

std::string with_value(std::string_view prefix, std::string_view value) {
    std::string message(prefix);
    message += value;
    return message;
}

}  // namespace

CliOptions parse_command_line(const std::vector<std::string_view>& args) {
    CliOptions options;
    std::vector<std::string_view> positionals;
    std::string first_error;
    bool show_help = false;
    bool show_version = false;
    bool end_of_options = false;
    bool saw_exclude_option = false;

    for (const std::string_view arg : args) {
        if (!end_of_options) {
            if (arg == "--") {
                end_of_options = true;
                continue;
            }
            if (arg == "-h" || arg == "--help") {
                show_help = true;
                continue;
            }
            if (arg == "-v" || arg == "--version") {
                show_version = true;
                continue;
            }
            if (arg == "--exclude-lower") {
                options.include_lower = false;
                saw_exclude_option = true;
                continue;
            }
            if (arg == "--exclude-upper") {
                options.include_upper = false;
                saw_exclude_option = true;
                continue;
            }

            // 以 '-' 开头但不是负数候选值的参数，一律视作未知选项。
            if (!arg.empty() && arg.front() == '-' && arg != "-" && !is_negative_number_candidate(arg)) {
                if (first_error.empty()) {
                    first_error = with_value("未知选项：", arg);
                }
                continue;
            }
        }

        positionals.push_back(arg);
    }

    // 帮助和版本优先于其他错误，符合常见命令行工具的习惯。
    if (show_help) {
        options.action = CliAction::ShowHelp;
        return options;
    }
    if (show_version) {
        options.action = CliAction::ShowVersion;
        return options;
    }
    if (!first_error.empty()) {
        options.action = CliAction::Error;
        options.error = std::move(first_error);
        return options;
    }

    if (positionals.empty()) {
        if (saw_exclude_option) {
            options.action = CliAction::Error;
            options.error = "使用 --exclude-lower 或 --exclude-upper 时，需要同时给出下限和上限。";
        } else {
            options.action = CliAction::Interactive;
        }
        return options;
    }

    if (positionals.size() == 1) {
        options.action = CliAction::Error;
        options.error = "缺少上限。用法：cev <下限> <上限> [--exclude-lower] [--exclude-upper]";
        return options;
    }
    if (positionals.size() > 2) {
        options.action = CliAction::Error;
        options.error = "参数过多。用法：cev <下限> <上限> [--exclude-lower] [--exclude-upper]";
        return options;
    }

    const auto lower = parse_integer(positionals[0]);
    if (!lower.has_value()) {
        options.action = CliAction::Error;
        options.error = with_value("下限不是有效的整数：", positionals[0]);
        return options;
    }

    const auto upper = parse_integer(positionals[1]);
    if (!upper.has_value()) {
        options.action = CliAction::Error;
        options.error = with_value("上限不是有效的整数：", positionals[1]);
        return options;
    }

    options.action = CliAction::RunRange;
    options.lower = *lower;
    options.upper = *upper;
    return options;
}

std::string version_text() {
    std::string text = version::kAppName;
    text += " v";
    text += version::kVersion;
    return text;
}

std::string help_text() {
    std::string text = version_text();
    text += R"(

把纠结交给随机。

用法：
  cev <下限> <上限> [选项]       直接输出一个结果数字
  cev                            交互式输入范围

选项：
  --exclude-lower                不包含下限（默认包含）
  --exclude-upper                不包含上限（默认包含）
  -h, --help                     显示此帮助
  -v, --version                  显示版本号

示例：
  cev 1 6                        在 1 到 6（含两端）中随机选一个
  cev -10 10 --exclude-lower     在 -9 到 10 中随机选一个
  cev 0 100 --exclude-upper      在 0 到 99 中随机选一个

说明：
  - 上下限必须是 64 位有符号整数。
  - 直接传参时标准输出只有结果数字，方便脚本继续处理。
  - 未指定包含选项时，两端都包含（即取等）。
)";
    return text;
}

}  // namespace cev
