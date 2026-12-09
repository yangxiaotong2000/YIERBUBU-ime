#include "../engine/PinyinEngine.h"

#include <iostream>
#include <string>

namespace {

bool Expect(const wchar_t* name, bool cond) {
    if (!cond) {
        std::wcerr << L"FAIL: " << name << L"\n";
        return false;
    }
    std::wcout << L"ok: " << name << L"\n";
    return true;
}

} // namespace

int wmain() {
    PinyinEngine engine;
    bool ok = true;

    ok &= Expect(L"push nihao", engine.PushLetter(L'n') && engine.PushLetter(L'i') &&
        engine.PushLetter(L'h') && engine.PushLetter(L'a') && engine.PushLetter(L'o'));
    ok &= Expect(L"preedit nihao", engine.preedit() == L"nihao");
    ok &= Expect(L"has candidates", !engine.candidates().empty());
    ok &= Expect(L"first is nihao word", engine.candidates().front() == L"你好");
    ok &= Expect(L"confirm", engine.ConfirmFirst());
    ok &= Expect(L"commit 你好", engine.last_commit() == L"你好");
    ok &= Expect(L"cleared", !engine.composing());

    engine.Clear();
    for (wchar_t ch : std::wstring(L"leisi")) engine.PushLetter(ch);
    ok &= Expect(L"select 3rd leisi", engine.Select(2));
    ok &= Expect(L"commit 雷斯", engine.last_commit() == L"雷斯");

    engine.Clear();
    for (wchar_t ch : std::wstring(L"xyz")) engine.PushLetter(ch);
    ok &= Expect(L"fallback candidate", !engine.candidates().empty());
    ok &= Expect(L"escape", engine.Escape());
    ok &= Expect(L"empty after escape", !engine.composing());

    if (!ok) {
        std::wcerr << L"engine_smoke FAILED\n";
        return 1;
    }
    std::wcout << L"engine_smoke PASSED\n";
    return 0;
}
