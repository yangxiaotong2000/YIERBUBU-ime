#include "ModeIndicator.h"
#include "TrayAnchor.h"

#include <shellapi.h>
#include <windowsx.h>

namespace {
constexpr COLORREF kColorKey = RGB(0xFF, 0x00, 0xFF);
}

ModeIndicator::~ModeIndicator() {
    Destroy();
}

bool ModeIndicator::Create(HINSTANCE instance) {
    instance_ = instance;
    WNDCLASSEXW wc{ sizeof(wc) };
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_HAND);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = kClassName;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    hwnd_ = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_LAYERED,
        kClassName,
        L"YIERBUBU Mode",
        WS_POPUP,
        0, 0, 0, 0,
        nullptr,
        nullptr,
        instance,
        this);
    if (!hwnd_) return false;
    // Transparent like system 「简体」— no dark plate.
    SetLayeredWindowAttributes(hwnd_, kColorKey, 0, LWA_COLORKEY);
    taskbar_created_msg_ = RegisterWindowMessageW(L"TaskbarCreated");
    return true;
}

void ModeIndicator::Destroy() {
    if (hwnd_) {
        KillTimer(hwnd_, 1);
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    visible_ = false;
}

void ModeIndicator::SetToggleCallback(ToggleCallback cb, void* ctx) {
    toggle_cb_ = cb;
    toggle_ctx_ = ctx;
}

int ModeIndicator::Dpi() const {
    if (!hwnd_) return 96;
    using GetDpiForWindowFn = UINT(WINAPI*)(HWND);
    static auto fn = reinterpret_cast<GetDpiForWindowFn>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
    if (fn) return static_cast<int>(fn(hwnd_));
    return 96;
}

int ModeIndicator::Scale(int px) const {
    return MulDiv(px, Dpi(), 96);
}

HFONT ModeIndicator::MakeFont(int px, int weight) const {
    // Match taskbar 「简体」 typography.
    return CreateFontW(Scale(px), 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS,
        L"Segoe UI");
}

SIZE ModeIndicator::MeasureGlyph() const {
    HDC hdc = GetDC(hwnd_);
    HFONT font = MakeFont(15, FW_NORMAL);
    HFONT old = (HFONT)SelectObject(hdc, font);
    const wchar_t* mode = english_mode_ ? L"英" : L"中";
    SIZE s{};
    GetTextExtentPoint32W(hdc, mode, 1, &s);
    SelectObject(hdc, old);
    DeleteObject(font);
    ReleaseDC(hwnd_, hdc);
    // Tight box — only the glyph, like system text.
    s.cx += Scale(4);
    s.cy += Scale(2);
    return s;
}

bool ModeIndicator::PlaceBesideJiantizi(int width, int height) {
    RECT jian{};
    if (!FindSystemJiantiziRect(&jian)) return false;

    // Prefer flush-left of 「简体」. If that hits another tray icon, sit just
    // above 「简体」 instead — never cover Feishu / notify icons.
    int x = jian.left - width - Scale(2);
    int y = jian.top + ((jian.bottom - jian.top) - height) / 2;

    RECT proposed{ x, y, x + width, y + height };
    if (TrayAnchorHitsNotifyIcon(proposed)) {
        x = jian.left;
        y = jian.top - height - Scale(2);
        // Keep above taskbar band if possible.
        HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
        RECT tb{};
        if (taskbar && GetWindowRect(taskbar, &tb) && y + height > tb.top) {
            y = tb.top - height - Scale(2);
        }
    }

    SetWindowPos(hwnd_, HWND_TOPMOST, x, y, width, height,
        SWP_NOACTIVATE | SWP_SHOWWINDOW);
    ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    return true;
}

void ModeIndicator::Relayout() {
    if (!hwnd_) return;
    const SIZE sz = MeasureGlyph();
    if (PlaceBesideJiantizi(sz.cx, sz.cy)) {
        visible_ = true;
        return;
    }
    ShowWindow(hwnd_, SW_HIDE);
}

void ModeIndicator::Show(bool english_mode) {
    english_mode_ = english_mode;
    visible_ = true;
    Relayout();
    SetTimer(hwnd_, 1, 1000, nullptr);
    if (IsWindowVisible(hwnd_)) {
        InvalidateRect(hwnd_, nullptr, TRUE);
        UpdateWindow(hwnd_);
    }
}

void ModeIndicator::Hide() {
    visible_ = false;
    if (hwnd_) {
        KillTimer(hwnd_, 1);
        ShowWindow(hwnd_, SW_HIDE);
    }
}

void ModeIndicator::SetEnglish(bool english_mode) {
    english_mode_ = english_mode;
    if (!visible_) return;
    Relayout();
    if (IsWindowVisible(hwnd_)) InvalidateRect(hwnd_, nullptr, TRUE);
}

LRESULT CALLBACK ModeIndicator::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    ModeIndicator* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<ModeIndicator*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<ModeIndicator*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self && self->taskbar_created_msg_ && msg == self->taskbar_created_msg_) {
        if (self->visible_) self->Relayout();
        return 0;
    }

    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (self) self->OnPaint(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_LBUTTONUP:
        if (self && self->toggle_cb_) self->toggle_cb_(self->toggle_ctx_);
        return 0;
    case WM_DISPLAYCHANGE:
    case WM_DPICHANGED:
    case WM_SETTINGCHANGE:
        if (self && self->visible_) self->Relayout();
        return 0;
    case WM_TIMER:
        if (self && self->visible_ && wParam == 1) self->Relayout();
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ModeIndicator::OnPaint(HDC hdc) {
    RECT rc{};
    GetClientRect(hwnd_, &rc);

    // Color-key fill → fully transparent, same look as system 「简体」 text.
    HBRUSH key = CreateSolidBrush(kColorKey);
    FillRect(hdc, &rc, key);
    DeleteObject(key);

    HFONT font = MakeFont(15, FW_NORMAL);
    HFONT old = (HFONT)SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(0xFF, 0xFF, 0xFF));

    const wchar_t* mode = english_mode_ ? L"英" : L"中";
    SIZE s{};
    GetTextExtentPoint32W(hdc, mode, 1, &s);
    TextOutW(hdc, (rc.right - s.cx) / 2, (rc.bottom - s.cy) / 2, mode, 1);

    SelectObject(hdc, old);
    DeleteObject(font);
}
