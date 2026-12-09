#pragma once

#include <windows.h>

// Tiny 中/英 glyph beside system 「简体」 (same plain text style).
class ModeIndicator {
public:
    using ToggleCallback = void (*)(void* ctx);

    ModeIndicator() = default;
    ~ModeIndicator();

    bool Create(HINSTANCE instance);
    void Destroy();
    void Show(bool english_mode);
    void Hide();
    void SetEnglish(bool english_mode);
    void SetToggleCallback(ToggleCallback cb, void* ctx);

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void OnPaint(HDC hdc);
    void Relayout();
    bool PlaceBesideJiantizi(int width, int height);
    SIZE MeasureGlyph() const;
    int Dpi() const;
    int Scale(int px) const;
    HFONT MakeFont(int px, int weight) const;

    HWND hwnd_ = nullptr;
    HINSTANCE instance_ = nullptr;
    bool english_mode_ = false;
    bool visible_ = false;
    UINT taskbar_created_msg_ = 0;
    ToggleCallback toggle_cb_ = nullptr;
    void* toggle_ctx_ = nullptr;
    static constexpr wchar_t kClassName[] = L"YierbubuImeModeIndicator";
};
