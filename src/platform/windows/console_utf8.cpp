#include "platform/windows/console_utf8.hpp"

#include <windows.h>

namespace cev::platform::windows {

Utf8ConsoleGuard::Utf8ConsoleGuard() noexcept {
    previous_output_code_page_ = GetConsoleOutputCP();
    // 0 表示标准输出不是控制台（例如被重定向到文件）；此时无需切换。
    if (previous_output_code_page_ != 0 && previous_output_code_page_ != CP_UTF8) {
        changed_ = SetConsoleOutputCP(CP_UTF8) != FALSE;
    }
}

Utf8ConsoleGuard::~Utf8ConsoleGuard() noexcept {
    if (changed_) {
        SetConsoleOutputCP(previous_output_code_page_);
    }
}

}  // namespace cev::platform::windows
