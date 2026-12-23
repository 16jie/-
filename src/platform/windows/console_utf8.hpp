#pragma once

namespace cev::platform::windows {

// 在作用域内把 Windows 控制台输出代码页切换为 UTF-8，并在离开时恢复。
// 这样命令行中的中文提示可以正常显示，又不会永久改变调用者的控制台设置。
class Utf8ConsoleGuard {
public:
    Utf8ConsoleGuard() noexcept;
    ~Utf8ConsoleGuard() noexcept;

    Utf8ConsoleGuard(const Utf8ConsoleGuard&) = delete;
    Utf8ConsoleGuard& operator=(const Utf8ConsoleGuard&) = delete;

private:
    unsigned int previous_output_code_page_ = 0;
    bool changed_ = false;
};

}  // namespace cev::platform::windows
