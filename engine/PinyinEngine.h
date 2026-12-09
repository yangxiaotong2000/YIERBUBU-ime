#pragma once

#include <string>
#include <vector>

// Simple pinyin engine for MVP; swap for librime later.
class PinyinEngine {
public:
    void Clear();
    bool PushLetter(wchar_t ch);
    bool Backspace();
    bool Select(size_t index);
    bool ConfirmFirst();
    bool Escape();

    const std::wstring& preedit() const { return preedit_; }
    const std::vector<std::wstring>& candidates() const { return candidates_; }
    const std::wstring& last_commit() const { return last_commit_; }
    bool composing() const { return !preedit_.empty(); }

private:
    void RefreshCandidates();

    std::wstring preedit_;
    std::vector<std::wstring> candidates_;
    std::wstring last_commit_;
};
