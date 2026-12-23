#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace cev {

enum class CliAction {
    RunRange,     // 直接按参数生成结果
    Interactive,  // 没有参数，进入交互式输入
    ShowHelp,
    ShowVersion,
    Error,
};

struct CliOptions {
    CliAction action = CliAction::Interactive;
    std::int64_t lower = 0;
    std::int64_t upper = 0;
    bool include_lower = true;
    bool include_upper = true;
    std::string error;
};

// args 不包含程序名本身（即 main 的 argv[1..]）。
CliOptions parse_command_line(const std::vector<std::string_view>& args);

std::string help_text();
std::string version_text();

}  // namespace cev
