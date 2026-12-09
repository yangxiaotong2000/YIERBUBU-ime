#include "../engine/Paths.h"
#include "../engine/RimeEngine.h"

#include <windows.h>

#include <cstdio>
#include <iostream>
#include <string>

namespace {

bool Expect(const char* name, bool cond) {
    if (!cond) {
        std::cerr << "FAIL: " << name << "\n";
        return false;
    }
    std::cout << "ok: " << name << "\n";
    return true;
}

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (n <= 1) return {};
    std::string out(static_cast<size_t>(n - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, out.data(), n, nullptr, nullptr);
    return out;
}

} // namespace

int wmain() {
    SetConsoleOutputCP(CP_UTF8);
    RimeEngine engine;
    const std::string shared = GetRimeSharedDataDirUtf8();
    const std::string user = GetRimeUserDataDirUtf8();
    std::cout << "shared=" << shared << "\n";
    std::cout << "user=" << user << "\n";

    if (!engine.Init(shared, user)) {
        std::cerr << "RimeEngine::Init failed\n";
        return 1;
    }

    bool ok = true;

    for (wchar_t ch : std::wstring(L"nihao")) {
        ok &= engine.PushLetter(ch);
    }
    ok &= Expect("push nihao", ok);
    ok &= Expect("has candidates", !engine.candidates().empty());
    ok &= Expect("confirm", engine.ConfirmFirst());
    ok &= Expect("got commit", !engine.last_commit().empty());
    std::cout << "commit=" << WideToUtf8(engine.last_commit()) << "\n";
    engine.Clear();

    // User-dict: repeatedly select a non-first candidate; it should stay listed
    // (and typically move forward after enough hits).
    for (wchar_t ch : std::wstring(L"wo")) engine.PushLetter(ch);
    if (engine.candidates().size() >= 3) {
        const std::wstring target = engine.candidates()[2];
        const std::string target_u8 = WideToUtf8(target);
        const int initial_pos = 2;
        engine.Clear();

        for (int n = 0; n < 8; ++n) {
            for (wchar_t ch : std::wstring(L"wo")) engine.PushLetter(ch);
            size_t found = static_cast<size_t>(-1);
            for (size_t i = 0; i < engine.candidates().size(); ++i) {
                if (engine.candidates()[i] == target) {
                    found = i;
                    break;
                }
            }
            if (found == static_cast<size_t>(-1)) {
                engine.Clear();
                continue;
            }
            ok &= engine.Select(found);
            engine.Clear();
        }

        for (wchar_t ch : std::wstring(L"wo")) engine.PushLetter(ch);
        int new_pos = -1;
        for (size_t i = 0; i < engine.candidates().size(); ++i) {
            if (engine.candidates()[i] == target) {
                new_pos = static_cast<int>(i);
                break;
            }
        }
        std::cout << "userdict target=" << target_u8
                  << " initial_pos=" << initial_pos
                  << " new_pos=" << new_pos << "\n";
        ok &= Expect("userdict still listed", new_pos >= 0);
        // Soft: after 8 selections, should not be worse than start (usually better).
        if (new_pos >= 0) {
            ok &= Expect("userdict not demoted", new_pos <= initial_pos);
        }
        engine.Clear();
    } else {
        std::cout << "skip userdict promote (not enough candidates)\n";
    }

    engine.Shutdown();
    if (!ok) {
        std::cerr << "rime_smoke FAILED\n";
        return 1;
    }
    std::cout << "rime_smoke PASSED\n";
    return 0;
}
