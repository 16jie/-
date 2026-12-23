#include "platform/windows/main_window.hpp"

#include <windows.h>

#include <commctrl.h>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "cev/version.hpp"
#include "core/integer.hpp"
#include "core/range.hpp"
#include "platform/windows/resource.h"

namespace cev::platform::windows {
namespace {

constexpr wchar_t kWindowClass[] = L"ChoiceEvangelion.MainWindow";

constexpr int kClientWidth = 460;
constexpr int kClientHeight = 420;
constexpr int kMargin = 28;
constexpr int kHeaderHeight = 88;

constexpr int kIdLowerEdit = 1001;
constexpr int kIdUpperEdit = 1002;
constexpr int kIdIncludeLower = 1003;
constexpr int kIdIncludeUpper = 1004;
constexpr int kIdRoll = 1005;

constexpr COLORREF kBackground = RGB(255, 255, 255);
constexpr COLORREF kHeader = RGB(58, 40, 104);
constexpr COLORREF kAccent = RGB(124, 255, 107);
constexpr COLORREF kText = RGB(48, 39, 68);
constexpr COLORREF kMuted = RGB(112, 103, 132);
constexpr COLORREF kError = RGB(188, 44, 58);
constexpr COLORREF kResultBackground = RGB(246, 242, 253);
constexpr COLORREF kResultBorder = RGB(222, 212, 242);
constexpr COLORREF kResultPlaceholder = RGB(192, 177, 224);
constexpr COLORREF kButton = RGB(92, 60, 172);
constexpr COLORREF kButtonHover = RGB(108, 73, 194);
constexpr COLORREF kButtonPressed = RGB(69, 43, 137);
constexpr COLORREF kButtonDisabled = RGB(170, 160, 190);

constexpr UINT_PTR kButtonSubclassId = 1;

std::wstring format_range_summary(std::int64_t lower, std::int64_t upper, bool include_lower,
                                  bool include_upper) {
    std::wstring summary = L"本次范围：";
    summary += std::to_wstring(lower);
    summary += L" 到 ";
    summary += std::to_wstring(upper);

    if (include_lower && include_upper) {
        summary += L"（含两端）";
    } else if (!include_lower && !include_upper) {
        summary += L"（不含两端）";
    } else if (!include_lower) {
        summary += L"（不含下限）";
    } else {
        summary += L"（不含上限）";
    }
    return summary;
}

}  // namespace

MainWindow::MainWindow(HINSTANCE instance) noexcept : instance_(instance) {}

MainWindow::~MainWindow() {
    if (instance_ != nullptr) {
        UnregisterClassW(kWindowClass, instance_);
    }
    destroy_resources();
}

int MainWindow::scale(int pixels) const noexcept {
    return MulDiv(pixels, dpi_, 96);
}

RECT MainWindow::result_box_rect() const noexcept {
    return RECT{scale(kMargin), scale(270), scale(kMargin + 404), scale(366)};
}

HFONT MainWindow::make_font(int pixel_height, int weight) const {
    return CreateFontW(-scale(pixel_height), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei UI");
}

bool MainWindow::create_resources() {
    HDC screen_dc = GetDC(nullptr);
    if (screen_dc != nullptr) {
        dpi_ = GetDeviceCaps(screen_dc, LOGPIXELSX);
        ReleaseDC(nullptr, screen_dc);
    }
    if (dpi_ <= 0) {
        dpi_ = 96;
    }

    white_brush_ = CreateSolidBrush(kBackground);
    title_font_ = make_font(25, 600);
    subtitle_font_ = make_font(13, 400);
    label_font_ = make_font(14, 400);
    edit_font_ = make_font(16, 400);
    check_font_ = make_font(14, 400);
    button_font_ = make_font(17, 600);
    eyebrow_font_ = make_font(12, 400);
    status_font_ = make_font(13, 400);

    const std::array<int, 4> result_heights{44, 36, 28, 22};
    for (std::size_t i = 0; i < result_fonts_.size(); ++i) {
        result_fonts_[i] = make_font(result_heights[i], 600);
    }

    if (white_brush_ == nullptr || title_font_ == nullptr || subtitle_font_ == nullptr ||
        label_font_ == nullptr || edit_font_ == nullptr || check_font_ == nullptr ||
        button_font_ == nullptr || eyebrow_font_ == nullptr || status_font_ == nullptr) {
        return false;
    }
    for (const HFONT font : result_fonts_) {
        if (font == nullptr) {
            return false;
        }
    }
    return true;
}

void MainWindow::destroy_resources() noexcept {
    auto destroy_font = [](HFONT& font) noexcept {
        if (font != nullptr) {
            DeleteObject(font);
            font = nullptr;
        }
    };

    destroy_font(title_font_);
    destroy_font(subtitle_font_);
    destroy_font(label_font_);
    destroy_font(edit_font_);
    destroy_font(check_font_);
    destroy_font(button_font_);
    destroy_font(eyebrow_font_);
    destroy_font(status_font_);
    for (HFONT& font : result_fonts_) {
        destroy_font(font);
    }

    if (white_brush_ != nullptr) {
        DeleteObject(white_brush_);
        white_brush_ = nullptr;
    }
}

bool MainWindow::create(int show_command) {
    if (!create_resources()) {
        return false;
    }

    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = &MainWindow::window_proc;
    window_class.hInstance = instance_;
    window_class.hIcon = static_cast<HICON>(LoadImageW(instance_, MAKEINTRESOURCEW(IDI_APP_ICON),
                                                       IMAGE_ICON, GetSystemMetrics(SM_CXICON),
                                                       GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
    window_class.hIconSm = static_cast<HICON>(LoadImageW(
        instance_, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
        GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.hbrBackground = white_brush_;
    window_class.lpszClassName = kWindowClass;

    if (RegisterClassExW(&window_class) == 0) {
        return false;
    }

    constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    constexpr DWORD ex_style = WS_EX_APPWINDOW;

    RECT window_rect{0, 0, scale(kClientWidth), scale(kClientHeight)};
    AdjustWindowRectEx(&window_rect, style, FALSE, ex_style);
    const int width = window_rect.right - window_rect.left;
    const int height = window_rect.bottom - window_rect.top;

    RECT work_area{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work_area, 0);
    const int x = work_area.left + ((work_area.right - work_area.left) - width) / 2;
    const int y = work_area.top + ((work_area.bottom - work_area.top) - height) / 2;

    hwnd_ = CreateWindowExW(ex_style, kWindowClass, version::kAppNameW, style, x, y, width, height,
                            nullptr, nullptr, instance_, this);
    if (hwnd_ == nullptr) {
        return false;
    }

    ShowWindow(hwnd_, show_command);
    UpdateWindow(hwnd_);

    if (lower_edit_ != nullptr) {
        SetFocus(lower_edit_);
        SendMessageW(lower_edit_, EM_SETSEL, 0, -1);
    }
    return true;
}

bool MainWindow::create_controls() {
    auto create_static = [this](const wchar_t* text, int x, int y, int width, int height,
                                HFONT font) -> HWND {
        HWND control = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_LEFT, x, y, width,
                                       height, hwnd_, nullptr, instance_, nullptr);
        if (control != nullptr) {
            SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        }
        return control;
    };

    auto create_edit = [this](const wchar_t* text, int id, int x, int y, int width,
                              int height) -> HWND {
        HWND control = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", text,
                                       WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_LEFT | ES_AUTOHSCROLL,
                                       x, y, width, height, hwnd_,
                                       reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance_,
                                       nullptr);
        if (control != nullptr) {
            SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(edit_font_), TRUE);
            SendMessageW(control, EM_SETLIMITTEXT, 24, 0);
        }
        return control;
    };

    auto create_checkbox = [this](const wchar_t* text, int id, int x, int y, int width,
                                  int height) -> HWND {
        HWND control = CreateWindowExW(0, L"BUTTON", text,
                                       WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, x, y,
                                       width, height, hwnd_,
                                       reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance_,
                                       nullptr);
        if (control != nullptr) {
            SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(check_font_), TRUE);
            SendMessageW(control, BM_SETCHECK, BST_CHECKED, 0);
        }
        return control;
    };

    const int left_x = scale(kMargin);
    const int right_x = scale(kMargin + 212);
    const int column_width = scale(192);
    const int label_y = scale(106);
    const int edit_y = scale(128);
    const int edit_height = scale(34);
    const int check_y = scale(172);
    const int check_height = scale(24);
    const int button_y = scale(212);
    const int button_height = scale(46);
    const int status_y = scale(378);
    const int status_height = scale(22);

    lower_label_ = create_static(L"下限", left_x, label_y, column_width, scale(20), label_font_);
    upper_label_ = create_static(L"上限", right_x, label_y, column_width, scale(20), label_font_);
    lower_edit_ = create_edit(L"1", kIdLowerEdit, left_x, edit_y, column_width, edit_height);
    upper_edit_ = create_edit(L"100", kIdUpperEdit, right_x, edit_y, column_width, edit_height);
    include_lower_check_ = create_checkbox(L"包含下限", kIdIncludeLower, left_x, check_y, column_width,
                                           check_height);
    include_upper_check_ = create_checkbox(L"包含上限", kIdIncludeUpper, right_x, check_y,
                                           column_width, check_height);

    roll_button_ = CreateWindowExW(0, L"BUTTON", L"帮我选一个",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, left_x, button_y,
                                   scale(404), button_height, hwnd_,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdRoll)), instance_,
                                   nullptr);
    if (roll_button_ != nullptr) {
        SendMessageW(roll_button_, WM_SETFONT, reinterpret_cast<WPARAM>(button_font_), TRUE);
        SetWindowSubclass(roll_button_, &MainWindow::button_subclass_proc, kButtonSubclassId,
                          reinterpret_cast<DWORD_PTR>(this));
    }


    const wchar_t* initial_status = L"上下限均为整数；取消勾选即排除该端点。";
    // 范围特别大（例如完整 int64 范围）时摘要可能很长：保持单行，超出部分用省略号，
    // 避免文字换行后被固定高度的状态栏裁掉。
    status_label_ = CreateWindowExW(
        0, L"STATIC", initial_status,
        WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP | SS_ENDELLIPSIS | SS_NOPREFIX, left_x, status_y,
        scale(404), status_height, hwnd_, nullptr, instance_, nullptr);
    if (status_label_ != nullptr) {
        SendMessageW(status_label_, WM_SETFONT, reinterpret_cast<WPARAM>(status_font_), TRUE);
    }

    if (lower_label_ == nullptr || upper_label_ == nullptr || lower_edit_ == nullptr ||
        upper_edit_ == nullptr || include_lower_check_ == nullptr || include_upper_check_ == nullptr ||
        roll_button_ == nullptr || status_label_ == nullptr) {
        return false;
    }

    tab_order_ = {lower_edit_, upper_edit_, include_lower_check_, include_upper_check_, roll_button_};
    return true;
}

LRESULT CALLBACK MainWindow::button_subclass_proc(HWND hwnd, UINT message, WPARAM w_param,
                                                  LPARAM l_param, UINT_PTR subclass_id,
                                                  DWORD_PTR ref_data) {
    (void)subclass_id;
    auto* window = reinterpret_cast<MainWindow*>(ref_data);

    switch (message) {
        case WM_MOUSEMOVE: {
            if (window != nullptr && !window->button_hover_) {
                window->button_hover_ = true;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            TRACKMOUSEEVENT track{};
            track.cbSize = sizeof(track);
            track.dwFlags = TME_LEAVE;
            track.hwndTrack = hwnd;
            TrackMouseEvent(&track);
            break;
        }
        case WM_MOUSELEAVE:
            if (window != nullptr) {
                window->button_hover_ = false;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            break;
        default:
            break;
    }
    return DefSubclassProc(hwnd, message, w_param, l_param);
}

LRESULT CALLBACK MainWindow::window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    MainWindow* window = nullptr;

    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(l_param);
        window = static_cast<MainWindow*>(create->lpCreateParams);
        window->hwnd_ = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
    } else {
        window = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (window != nullptr) {
        return window->handle_message(message, w_param, l_param);
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

LRESULT MainWindow::handle_message(UINT message, WPARAM w_param, LPARAM l_param) {
    switch (message) {
        case WM_CREATE:
            return create_controls() ? 0 : -1;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT paint_struct{};
            HDC dc = BeginPaint(hwnd_, &paint_struct);
            if (dc != nullptr) {
                paint(dc);
                EndPaint(hwnd_, &paint_struct);
            }
            return 0;
        }

        case WM_COMMAND:
            if (LOWORD(w_param) == kIdRoll && HIWORD(w_param) == BN_CLICKED) {
                roll();
                return 0;
            }
            break;

        case WM_DRAWITEM:
            if (static_cast<int>(w_param) == kIdRoll) {
                const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(l_param);
                if (item != nullptr) {
                    draw_owner_draw_button(*item);
                }
                return TRUE;
            }
            break;

        case WM_CTLCOLORSTATIC: {
            HDC dc = reinterpret_cast<HDC>(w_param);
            const HWND control = reinterpret_cast<HWND>(l_param);
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, control == status_label_ ? (status_is_error_ ? kError : kMuted) : kText);
            return reinterpret_cast<LRESULT>(white_brush_);
        }

        case WM_CTLCOLORBTN: {
            HDC dc = reinterpret_cast<HDC>(w_param);
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, kText);
            return reinterpret_cast<LRESULT>(white_brush_);
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        default:
            break;
    }

    return DefWindowProcW(hwnd_, message, w_param, l_param);
}

std::optional<std::int64_t> MainWindow::read_edit(HWND edit) const {
    const int length = GetWindowTextLengthW(edit);
    if (length <= 0) {
        return std::nullopt;
    }

    std::wstring text(static_cast<std::size_t>(length) + 1, L'\0');
    const int copied = GetWindowTextW(edit, text.data(), length + 1);
    if (copied <= 0) {
        return std::nullopt;
    }
    text.resize(static_cast<std::size_t>(copied));

    // parse_integer 接受 ASCII。界面里出现全角数字等非 ASCII 字符时按无效输入处理。
    std::string ascii;
    ascii.reserve(text.size());
    for (const wchar_t ch : text) {
        if (ch > 0x7F) {
            return std::nullopt;
        }
        ascii.push_back(static_cast<char>(ch));
    }
    return parse_integer(ascii);
}

void MainWindow::show_error(std::wstring message, HWND focus_target) {
    has_result_ = false;
    status_is_error_ = true;
    SetWindowTextW(status_label_, message.c_str());
    InvalidateRect(status_label_, nullptr, TRUE);
    InvalidateRect(hwnd_, nullptr, FALSE);

    if (focus_target != nullptr) {
        SetFocus(focus_target);
        if (focus_target == lower_edit_ || focus_target == upper_edit_) {
            SendMessageW(focus_target, EM_SETSEL, 0, -1);
        }
    }
}

void MainWindow::roll() {
    const auto lower = read_edit(lower_edit_);
    if (!lower.has_value()) {
        show_error(L"下限必须是有效的整数（例如 -10）。", lower_edit_);
        return;
    }

    const auto upper = read_edit(upper_edit_);
    if (!upper.has_value()) {
        show_error(L"上限必须是有效的整数（例如 100）。", upper_edit_);
        return;
    }

    const bool include_lower = SendMessageW(include_lower_check_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    const bool include_upper = SendMessageW(include_upper_check_, BM_GETCHECK, 0, 0) == BST_CHECKED;

    const IntegerRange range{*lower, *upper, include_lower, include_upper};
    const RangeResolution resolution = resolve_range(range);

    if (resolution.status == RangeStatus::LowerAboveUpper) {
        show_error(L"下限不能大于上限。", upper_edit_);
        return;
    }
    if (resolution.status == RangeStatus::Empty) {
        show_error(L"当前范围内没有可选的整数，请调整上下限或包含选项。", lower_edit_);
        return;
    }

    result_ = engine_.next(resolution.range);
    has_result_ = true;
    status_is_error_ = false;
    const std::wstring summary = format_range_summary(*lower, *upper, include_lower, include_upper);
    SetWindowTextW(status_label_, summary.c_str());
    InvalidateRect(status_label_, nullptr, TRUE);
    InvalidateRect(hwnd_, nullptr, FALSE);
    UpdateWindow(hwnd_);
}

void MainWindow::focus_next(bool backward) {
    if (tab_order_.empty()) {
        return;
    }

    const HWND current = GetFocus();
    int index = -1;
    for (std::size_t i = 0; i < tab_order_.size(); ++i) {
        if (tab_order_[i] == current) {
            index = static_cast<int>(i);
            break;
        }
    }

    const int count = static_cast<int>(tab_order_.size());
    int next_index = 0;
    if (index < 0) {
        next_index = backward ? count - 1 : 0;
    } else {
        next_index = (index + (backward ? -1 : 1) + count) % count;
    }

    HWND next = tab_order_[static_cast<std::size_t>(next_index)];
    SetFocus(next);
    if (next == lower_edit_ || next == upper_edit_) {
        SendMessageW(next, EM_SETSEL, 0, -1);
    }
}

void MainWindow::paint(HDC target_dc) {
    RECT client{};
    GetClientRect(hwnd_, &client);
    const int width = client.right;
    const int height = client.bottom;
    if (width <= 0 || height <= 0) {
        return;
    }

    HDC memory_dc = CreateCompatibleDC(target_dc);
    HBITMAP bitmap = CreateCompatibleBitmap(target_dc, width, height);
    if (memory_dc == nullptr || bitmap == nullptr) {
        if (bitmap != nullptr) {
            DeleteObject(bitmap);
        }
        if (memory_dc != nullptr) {
            DeleteDC(memory_dc);
        }
        return;
    }

    const HGDIOBJ old_bitmap = SelectObject(memory_dc, bitmap);

    HBRUSH background_brush = CreateSolidBrush(kBackground);
    FillRect(memory_dc, &client, background_brush);
    DeleteObject(background_brush);

    // 顶部深紫色标题区与底部的霓虹绿细线。
    RECT header{0, 0, width, scale(kHeaderHeight)};
    HBRUSH header_brush = CreateSolidBrush(kHeader);
    FillRect(memory_dc, &header, header_brush);
    DeleteObject(header_brush);

    RECT accent{0, scale(kHeaderHeight - 3), width, scale(kHeaderHeight)};
    HBRUSH accent_brush = CreateSolidBrush(kAccent);
    FillRect(memory_dc, &accent, accent_brush);
    DeleteObject(accent_brush);

    SetBkMode(memory_dc, TRANSPARENT);
    SetTextColor(memory_dc, RGB(255, 255, 255));
    HGDIOBJ old_font = SelectObject(memory_dc, title_font_);
    RECT title_rect{scale(kMargin), scale(14), width - scale(kMargin), scale(48)};
    DrawTextW(memory_dc, version::kAppNameW, -1, &title_rect,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    const std::wstring subtitle = std::wstring(L"v") + version::kVersionW + L" · 把纠结交给随机";
    SelectObject(memory_dc, subtitle_font_);
    SetTextColor(memory_dc, RGB(211, 199, 237));
    RECT subtitle_rect{scale(kMargin), scale(50), width - scale(kMargin), scale(72)};
    DrawTextW(memory_dc, subtitle.c_str(), static_cast<int>(subtitle.size()), &subtitle_rect,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    // 结果卡片。
    const RECT box = result_box_rect();
    HBRUSH box_brush = CreateSolidBrush(kResultBackground);
    HPEN box_pen = CreatePen(PS_SOLID, 1, kResultBorder);
    const HGDIOBJ old_brush = SelectObject(memory_dc, box_brush);
    const HGDIOBJ old_pen = SelectObject(memory_dc, box_pen);
    RoundRect(memory_dc, box.left, box.top, box.right, box.bottom, scale(18), scale(18));
    SelectObject(memory_dc, old_pen);
    SelectObject(memory_dc, old_brush);
    DeleteObject(box_pen);
    DeleteObject(box_brush);

    SelectObject(memory_dc, eyebrow_font_);
    SetTextColor(memory_dc, kMuted);
    RECT eyebrow_rect{box.left + scale(18), box.top + scale(12), box.right - scale(18),
                      box.top + scale(30)};
    DrawTextW(memory_dc, L"结果", -1, &eyebrow_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const std::wstring value_text = has_result_ ? std::to_wstring(result_) : L"？";
    const int available_width = (box.right - box.left) - scale(36);
    HFONT chosen_font = result_fonts_.back();
    for (const HFONT candidate : result_fonts_) {
        SelectObject(memory_dc, candidate);
        SIZE size{};
        GetTextExtentPoint32W(memory_dc, value_text.c_str(), static_cast<int>(value_text.size()), &size);
        if (size.cx <= available_width) {
            chosen_font = candidate;
            break;
        }
    }

    SelectObject(memory_dc, chosen_font);
    SetTextColor(memory_dc, has_result_ ? kHeader : kResultPlaceholder);
    RECT value_rect{box.left + scale(10), box.top + scale(28), box.right - scale(10),
                    box.bottom - scale(8)};
    DrawTextW(memory_dc, value_text.c_str(), static_cast<int>(value_text.size()), &value_rect,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    BitBlt(target_dc, 0, 0, width, height, memory_dc, 0, 0, SRCCOPY);

    SelectObject(memory_dc, old_font);
    SelectObject(memory_dc, old_bitmap);
    DeleteObject(bitmap);
    DeleteDC(memory_dc);
}

void MainWindow::draw_owner_draw_button(const DRAWITEMSTRUCT& item) {
    HDC dc = item.hDC;
    if (dc == nullptr) {
        return;
    }

    const RECT bounds = item.rcItem;
    FillRect(dc, &bounds, white_brush_);

    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    COLORREF fill_color = button_hover_ ? kButtonHover : kButton;
    if (disabled) {
        fill_color = kButtonDisabled;
    } else if (pressed) {
        fill_color = kButtonPressed;
    }

    HBRUSH button_brush = CreateSolidBrush(fill_color);
    HPEN button_pen = CreatePen(PS_SOLID, 1, fill_color);
    const HGDIOBJ old_brush = SelectObject(dc, button_brush);
    const HGDIOBJ old_pen = SelectObject(dc, button_pen);
    const int radius = scale(18);
    RoundRect(dc, bounds.left, bounds.top, bounds.right, bounds.bottom, radius, radius);
    SelectObject(dc, old_pen);
    SelectObject(dc, old_brush);
    DeleteObject(button_pen);
    DeleteObject(button_brush);

    RECT text_rect = bounds;
    if (pressed) {
        OffsetRect(&text_rect, 0, scale(1));
    }
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    const HGDIOBJ old_font = SelectObject(dc, button_font_);
    DrawTextW(dc, L"帮我选一个", -1, &text_rect,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old_font);

    if ((item.itemState & ODS_FOCUS) != 0) {
        RECT focus_rect = bounds;
        InflateRect(&focus_rect, -scale(5), -scale(5));
        DrawFocusRect(dc, &focus_rect);
    }
}

}  // namespace cev::platform::windows
