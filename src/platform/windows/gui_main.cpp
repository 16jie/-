#include <windows.h>

#include <commctrl.h>

#include <exception>

#include "cev/version.hpp"
#include "platform/windows/main_window.hpp"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show_command) {
    INITCOMMONCONTROLSEX common_controls{};
    common_controls.dwSize = sizeof(common_controls);
    common_controls.dwICC = ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&common_controls);

    try {
        cev::platform::windows::MainWindow window(instance);
        if (!window.create(show_command)) {
            MessageBoxW(nullptr, L"窗口创建失败，请重新安装或查看系统日志。", cev::version::kAppNameW,
                        MB_OK | MB_ICONERROR);
            return 1;
        }

        MSG message{};
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            const HWND main_window = window.handle();
            if (message.message == WM_KEYDOWN &&
                (message.hwnd == main_window || IsChild(main_window, message.hwnd))) {
                if (message.wParam == VK_TAB) {
                    window.focus_next((GetKeyState(VK_SHIFT) & 0x8000) != 0);
                    continue;
                }
                if (message.wParam == VK_RETURN) {
                    window.roll();
                    continue;
                }
            }

            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        return 0;
    } catch (const std::exception&) {
        MessageBoxW(nullptr, L"程序启动失败，请重新安装。", cev::version::kAppNameW,
                    MB_OK | MB_ICONERROR);
        return 1;
    } catch (...) {
        MessageBoxW(nullptr, L"程序启动失败，请重新安装。", cev::version::kAppNameW,
                    MB_OK | MB_ICONERROR);
        return 1;
    }
}
