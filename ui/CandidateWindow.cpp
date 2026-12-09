#include "CandidateWindow.h"

#include <algorithm>

CandidateWindow::CandidateWindow() = default;

CandidateWindow::~CandidateWindow() {
    Destroy();
}

CandidateWindow::Theme CandidateWindow::ThemeFor(PetBridge::Character ch) const {
    if (ch == PetBridge::Character::Bubu) {
        return Theme{
            RGB(0xCC, 0xCC, 0xCC),
            RGB(0x92, 0x92, 0x92),
            RGB(0x34, 0x34, 0x34),
            RGB(0x6A, 0x6A, 0x6A),
            RGB(0xEE, 0xEE, 0xEE),
            RGB(0xFE, 0xCA, 0x8C),
            RGB(0x34, 0x34, 0x34),
        };
    }
    return Theme{
        RGB(0xF7, 0xE7, 0xDA),
        RGB(0xED, 0xC5, 0x84),
        RGB(0x58, 0x34, 0x2C),
        RGB(0x8A, 0x6A, 0x5A),
        RGB(0xFF, 0xFD, 0xF6),
        RGB(0xEF, 0xB1, 0xC0),
        RGB(0x58, 0x34, 0x2C),
    };
}

bool CandidateWindow::Create(HINSTANCE instance) {
    instance_ = instance;
    WNDCLASSEXW wc{ sizeof(wc) };
    wc.style = CS_IME | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = kClassName;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    hwnd_ = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_LAYERED,
        kClassName,
        L"",
        WS_POPUP,
        0, 0, 0, 0,
        nullptr,
        nullptr,
        instance,
        this);
    if (!hwnd_) return false;
    SetLayeredWindowAttributes(hwnd_, 0, 248, LWA_ALPHA);
    return true;
}

void CandidateWindow::Destroy() {
    if (hwnd_) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    visible_ = false;
}

int CandidateWindow::Dpi() const {
    if (!hwnd_) return 96;
    using GetDpiForWindowFn = UINT(WINAPI*)(HWND);
    static auto fn = reinterpret_cast<GetDpiForWindowFn>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
    if (fn) return static_cast<int>(fn(hwnd_));
    HDC hdc = GetDC(hwnd_);
    const int dpi = GetDeviceCaps(hdc, LOGPIXELSX);
    ReleaseDC(hwnd_, hdc);
    return dpi > 0 ? dpi : 96;
}

int CandidateWindow::Scale(int px) const {
    return MulDiv(px, Dpi(), 96);
}

HFONT CandidateWindow::MakeFont(int px, int weight) const {
    return CreateFontW(Scale(px), 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS,
        L"Microsoft YaHei UI");
}

void CandidateWindow::Show(const std::wstring& preedit,
                           const std::vector<std::wstring>& candidates,
                           size_t selected,
                           bool /*english_mode*/,
                           POINT caret) {
    preedit_ = preedit;
    candidates_ = candidates;
    selected_ = selected;
    character_ = PetBridge::GetActiveCharacter();
    if (preedit_.empty() && candidates_.empty()) {
        Hide();
        return;
    }

    HDC hdc = GetDC(hwnd_);
    HFONT fontPre = MakeFont(13, FW_SEMIBOLD);
    HFONT fontCand = MakeFont(14, FW_NORMAL);
    HFONT fontHint = MakeFont(10, FW_NORMAL);
    HFONT old = (HFONT)SelectObject(hdc, fontPre);

    const int padX = Scale(6);
    const int padY = Scale(5);
    const int gap = Scale(3);
    const int candGap = Scale(3);

    SIZE preeditSize{};
    if (!preedit_.empty()) {
        GetTextExtentPoint32W(hdc, preedit_.c_str(), (int)preedit_.size(), &preeditSize);
    }

    SelectObject(hdc, fontCand);
    int candWidth = 0;
    int candHeight = Scale(20);
    const size_t showN = (std::min)(candidates_.size(), size_t{9});
    for (size_t i = 0; i < showN; ++i) {
        wchar_t buf[128];
        wsprintfW(buf, L"%d.%s", (int)i + 1, candidates_[i].c_str());
        SIZE s{};
        GetTextExtentPoint32W(hdc, buf, lstrlenW(buf), &s);
        candWidth += s.cx + candGap + Scale(8);
        candHeight = (std::max)(candHeight, static_cast<int>(s.cy) + Scale(4));
    }

    SelectObject(hdc, fontHint);
    SIZE hintSize{};
    const wchar_t* hint = L"=/翻页  Shift中英";
    GetTextExtentPoint32W(hdc, hint, lstrlenW(hint), &hintSize);

    SelectObject(hdc, old);
    DeleteObject(fontPre);
    DeleteObject(fontCand);
    DeleteObject(fontHint);
    ReleaseDC(hwnd_, hdc);

    const int contentW = (std::max)(static_cast<int>(hintSize.cx),
        (std::max)(static_cast<int>(preeditSize.cx), candWidth));
    const int width = contentW + padX * 2;
    int height = padY;
    if (!preedit_.empty()) height += Scale(16) + gap;
    if (!candidates_.empty()) height += candHeight + gap;
    height += Scale(12) + padY;

    const POINT anchor = PetBridge::AnchorBesidePetOrCaret(caret, width, height);
    SetWindowPos(hwnd_, HWND_TOPMOST, anchor.x, anchor.y, width, height,
        SWP_NOACTIVATE | SWP_SHOWWINDOW);
    visible_ = true;
    InvalidateRect(hwnd_, nullptr, TRUE);
}

void CandidateWindow::Hide() {
    if (hwnd_) ShowWindow(hwnd_, SW_HIDE);
    visible_ = false;
    preedit_.clear();
    candidates_.clear();
    selected_ = 0;
}

LRESULT CALLBACK CandidateWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    CandidateWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<CandidateWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<CandidateWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    switch (msg) {
    case WM_DPICHANGED: {
        if (self && self->visible_) {
            InvalidateRect(hwnd, nullptr, TRUE);
        }
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (self) self->OnPaint(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void CandidateWindow::OnPaint(HDC hdc) {
    RECT rc{};
    GetClientRect(hwnd_, &rc);

    const Theme theme = ThemeFor(character_);

    HBRUSH bg = CreateSolidBrush(theme.deck);
    FillRect(hdc, &rc, bg);
    DeleteObject(bg);

    const int radius = Scale(6);
    HPEN pen = CreatePen(PS_SOLID, Scale(1), theme.frame);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    RoundRect(hdc, rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom - 1, radius, radius);
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(pen);

    SetBkMode(hdc, TRANSPARENT);
    HFONT fontPre = MakeFont(13, FW_SEMIBOLD);
    HFONT fontCand = MakeFont(14, FW_NORMAL);
    HFONT fontHint = MakeFont(10, FW_NORMAL);
    HFONT old = (HFONT)SelectObject(hdc, fontPre);

    const int padX = Scale(6);
    const int padY = Scale(5);
    const int gap = Scale(3);
    int y = padY;

    SelectObject(hdc, fontPre);
    SetTextColor(hdc, theme.ink);
    if (!preedit_.empty()) {
        TextOutW(hdc, padX, y, preedit_.c_str(), (int)preedit_.size());
        y += Scale(16) + gap;
    }

    if (!candidates_.empty()) {
        SelectObject(hdc, fontCand);
        int x = padX;
        const int candH = Scale(20);
        const size_t showN = (std::min)(candidates_.size(), size_t{9});
        for (size_t i = 0; i < showN; ++i) {
            wchar_t buf[128];
            wsprintfW(buf, L"%d.%s", (int)i + 1, candidates_[i].c_str());
            SIZE s{};
            GetTextExtentPoint32W(hdc, buf, lstrlenW(buf), &s);
            const int boxW = s.cx + Scale(8);
            RECT box{ x, y, x + boxW, y + candH };

            const COLORREF fill = (i == selected_) ? theme.selected : theme.key;
            HBRUSH keyBrush = CreateSolidBrush(fill);
            HPEN keyPen = CreatePen(PS_SOLID, 1, theme.frame);
            HGDIOBJ kp = SelectObject(hdc, keyPen);
            HGDIOBJ kb = SelectObject(hdc, keyBrush);
            RoundRect(hdc, box.left, box.top, box.right, box.bottom, Scale(5), Scale(5));
            SelectObject(hdc, kp);
            SelectObject(hdc, kb);
            DeleteObject(keyBrush);
            DeleteObject(keyPen);

            SetTextColor(hdc, (i == selected_) ? theme.selectedInk : theme.ink);
            TextOutW(hdc, x + Scale(4), y + Scale(2), buf, lstrlenW(buf));
            x += boxW + Scale(3);
        }
        y += candH + gap;
    }

    SelectObject(hdc, fontHint);
    SetTextColor(hdc, theme.muted);
    const wchar_t* hint = L"=/翻页  Shift中英";
    TextOutW(hdc, padX, y, hint, lstrlenW(hint));

    SelectObject(hdc, old);
    DeleteObject(fontPre);
    DeleteObject(fontCand);
    DeleteObject(fontHint);
}
