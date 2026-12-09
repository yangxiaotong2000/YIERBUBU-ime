#pragma once

#include <windows.h>

#include <string>
#include <vector>

#include "../engine/PetBridge.h"

class CandidateWindow {
public:
    CandidateWindow();
    ~CandidateWindow();

    bool Create(HINSTANCE instance);
    void Destroy();
    void Show(const std::wstring& preedit,
              const std::vector<std::wstring>& candidates,
              size_t selected,
              bool english_mode,
              POINT caret);
    void Hide();
    bool visible() const { return visible_; }

private:
    struct Theme {
        COLORREF deck;
        COLORREF frame;
        COLORREF ink;
        COLORREF muted;
        COLORREF key;
        COLORREF selected;
        COLORREF selectedInk;
    };

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void OnPaint(HDC hdc);
    int Dpi() const;
    int Scale(int px) const;
    HFONT MakeFont(int px, int weight) const;
    Theme ThemeFor(PetBridge::Character ch) const;

    HWND hwnd_ = nullptr;
    HINSTANCE instance_ = nullptr;
    std::wstring preedit_;
    std::vector<std::wstring> candidates_;
    size_t selected_ = 0;
    bool visible_ = false;
    PetBridge::Character character_ = PetBridge::Character::Yier;
    static constexpr wchar_t kClassName[] = L"YierbubuImeCandidate";
};
