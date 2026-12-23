#pragma once

#include <windows.h>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/random_engine.hpp"

namespace cev::platform::windows {

// v0.1 的桌面窗口。界面只负责收集输入和展示结果，
// 范围校验与随机数算法全部复用可移植的 core 模块。
class MainWindow {
public:
    explicit MainWindow(HINSTANCE instance) noexcept;
    ~MainWindow();

    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    // 注册窗口类、创建窗口并显示。失败时返回 false。
    bool create(int show_command);

    HWND handle() const noexcept { return hwnd_; }

    // 由消息循环调用：Enter 触发抽选，Tab / Shift+Tab 切换焦点。
    void roll();
    void focus_next(bool backward);

private:
    static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
    static LRESULT CALLBACK button_subclass_proc(HWND hwnd, UINT message, WPARAM w_param,
                                                 LPARAM l_param, UINT_PTR subclass_id,
                                                 DWORD_PTR ref_data);
    LRESULT handle_message(UINT message, WPARAM w_param, LPARAM l_param);

    bool create_controls();
    bool create_resources();
    void destroy_resources() noexcept;

    int scale(int pixels) const noexcept;
    RECT result_box_rect() const noexcept;

    std::optional<std::int64_t> read_edit(HWND edit) const;
    void show_error(std::wstring message, HWND focus_target);

    void paint(HDC target_dc);
    void draw_owner_draw_button(const DRAWITEMSTRUCT& item);
    HFONT make_font(int pixel_height, int weight) const;

    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;

    HWND lower_label_ = nullptr;
    HWND upper_label_ = nullptr;
    HWND lower_edit_ = nullptr;
    HWND upper_edit_ = nullptr;
    HWND include_lower_check_ = nullptr;
    HWND include_upper_check_ = nullptr;
    HWND roll_button_ = nullptr;
    HWND status_label_ = nullptr;

    HFONT title_font_ = nullptr;
    HFONT subtitle_font_ = nullptr;
    HFONT label_font_ = nullptr;
    HFONT edit_font_ = nullptr;
    HFONT check_font_ = nullptr;
    HFONT button_font_ = nullptr;
    HFONT eyebrow_font_ = nullptr;
    HFONT status_font_ = nullptr;
    std::array<HFONT, 4> result_fonts_{};

    HBRUSH white_brush_ = nullptr;

    int dpi_ = 96;
    RandomEngine engine_;

    bool has_result_ = false;
    std::int64_t result_ = 0;
    bool status_is_error_ = false;
    bool button_hover_ = false;

    std::vector<HWND> tab_order_;
};

}  // namespace cev::platform::windows
