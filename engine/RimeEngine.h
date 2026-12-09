#pragma once

#include <string>
#include <vector>
#include <cstdint>

// librime-backed engine with the same surface as the demo PinyinEngine.
class RimeEngine {
public:
    RimeEngine();
    ~RimeEngine();

    RimeEngine(const RimeEngine&) = delete;
    RimeEngine& operator=(const RimeEngine&) = delete;

    // shared_dir: schema/dicts next to the DLL; user_dir: %APPDATA%\YIERBUBU-ime
    bool Init(const std::string& shared_dir, const std::string& user_dir);
    void Shutdown();

    void Clear();
    bool PushLetter(wchar_t ch);
    bool PushKey(int keycode, int mask = 0); // ASCII / punct key into Rime
    bool Backspace();
    bool Select(size_t index);
    bool ConfirmFirst();
    bool Escape();
    bool MoveHighlight(int delta); // -1 left, +1 right
    bool ChangePage(int delta);    // -1 prev page, +1 next page
    bool SetAsciiMode(bool ascii);
    bool SetAsciiPunct(bool ascii);
    bool has_prev_page() const { return has_prev_page_; }
    bool has_next_page() const { return has_next_page_; }

    const std::wstring& preedit() const { return preedit_; }
    const std::vector<std::wstring>& candidates() const { return candidates_; }
    const std::wstring& last_commit() const { return last_commit_; }
    size_t highlighted() const { return highlighted_; }
    bool composing() const { return !preedit_.empty() || !candidates_.empty(); }
    bool ready() const { return ready_; }

private:
    void SyncState();
    bool ProcessKey(int keycode, int mask = 0);

    bool ready_ = false;
    uintptr_t session_ = 0;
    std::wstring preedit_;
    std::vector<std::wstring> candidates_;
    std::wstring last_commit_;
    size_t highlighted_ = 0;
    bool has_prev_page_ = false;
    bool has_next_page_ = false;
};
