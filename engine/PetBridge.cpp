#include "PetBridge.h"

#include <shellapi.h>

#include <fstream>
#include <string>
#include <vector>

namespace PetBridge {
namespace {

struct EnumCtx {
    HWND best = nullptr;
    DWORD bestArea = 0;
};

bool IsPetProcessName(const std::wstring& path) {
    const auto slash = path.find_last_of(L"\\/");
    const std::wstring name = (slash == std::wstring::npos) ? path : path.substr(slash + 1);
    return _wcsicmp(name.c_str(), L"yierbubu.exe") == 0;
}

std::wstring ProcessImagePath(DWORD pid) {
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc) return {};
    wchar_t buf[MAX_PATH]{};
    DWORD size = MAX_PATH;
    std::wstring out;
    if (QueryFullProcessImageNameW(proc, 0, buf, &size)) out.assign(buf, size);
    CloseHandle(proc);
    return out;
}

BOOL CALLBACK EnumProc(HWND hwnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<EnumCtx*>(lParam);
    // Tauri pet window is owned by the tray icon — do NOT skip owned windows.
    if (!IsWindow(hwnd)) return TRUE;
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    if (!(style & WS_VISIBLE) && !IsWindowVisible(hwnd)) return TRUE;

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid) return TRUE;
    const std::wstring path = ProcessImagePath(pid);
    if (path.empty() || !IsPetProcessName(path)) return TRUE;

    RECT rc{};
    if (!GetWindowRect(hwnd, &rc)) return TRUE;
    const int w = rc.right - rc.left;
    const int h = rc.bottom - rc.top;
    if (w < 80 || h < 80) return TRUE; // skip tray / tiny helpers
    // Prefer the main pet canvas (roughly square / landscape, not ultra-wide).
    if (w > 1200 && h < 200) return TRUE;

    const DWORD area = static_cast<DWORD>(w) * static_cast<DWORD>(h);
    if (area > ctx->bestArea) {
        ctx->bestArea = area;
        ctx->best = hwnd;
    }
    return TRUE;
}

HWND FindPetHwnd() {
    EnumCtx ctx;
    EnumWindows(EnumProc, reinterpret_cast<LPARAM>(&ctx));
    if (ctx.best) return ctx.best;
    if (HWND titled = FindWindowW(nullptr, L"YIERBUBU")) return titled;
    return nullptr;
}

std::wstring ReadFirstLine(const std::wstring& path) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"rt, ccs=UTF-8") != 0 || !f) return {};
    wchar_t line[MAX_PATH]{};
    std::wstring out;
    if (fgetws(line, MAX_PATH, f)) {
        out = line;
        while (!out.empty() && (out.back() == L'\n' || out.back() == L'\r' || out.back() == L' '))
            out.pop_back();
        // Strip UTF-8 BOM if written as narrow and re-read — keep simple trim.
        if (!out.empty() && out[0] == 0xFEFF) out.erase(0, 1);
    }
    fclose(f);
    return out;
}

std::vector<std::wstring> CandidateExePaths() {
    std::vector<std::wstring> paths;
    wchar_t envPath[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"YIERBUBU_PET_EXE", envPath, MAX_PATH) > 0) {
        paths.emplace_back(envPath);
    }

    // IME companion install (does not replace the original YIERBUBU pet).
    wchar_t appdata[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"APPDATA", appdata, MAX_PATH) > 0) {
        const std::wstring link = std::wstring(appdata) + L"\\YIERBUBU-ime\\linked_pet.txt";
        const std::wstring linked = ReadFirstLine(link);
        if (!linked.empty()) paths.push_back(linked);
    }
    wchar_t local[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH) > 0) {
        paths.push_back(std::wstring(local) + L"\\YIERBUBU-ime\\pet\\yierbubu.exe");
        // Original pet locations (fallback only).
        paths.push_back(std::wstring(local) + L"\\YIERBUBU\\yierbubu.exe");
        paths.push_back(std::wstring(local) + L"\\Programs\\YIERBUBU\\yierbubu.exe");
    }

    // Dev layout: <ime>/pet/bin/yierbubu.exe next to repo / beside DLL tree.
    paths.emplace_back(L"D:\\YIERBUBU-ime\\pet\\bin\\yierbubu.exe");
    paths.emplace_back(L"D:\\YIERBUBU\\yierbubu.exe");

    wchar_t user[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"USERPROFILE", user, MAX_PATH) > 0) {
        paths.push_back(std::wstring(user) + L"\\Desktop\\YIERBUBU\\yierbubu.exe");
    }
    return paths;
}

bool LaunchPet() {
    for (const auto& path : CandidateExePaths()) {
        if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
        const HINSTANCE hi = ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        if (reinterpret_cast<INT_PTR>(hi) > 32) return true;
    }
    return false;
}

std::string ReadUtf8File(const std::wstring& path) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"rb") != 0 || !f) return {};
    std::string data;
    char buf[4096];
    while (size_t n = fread(buf, 1, sizeof(buf), f)) data.append(buf, n);
    fclose(f);
    return data;
}

} // namespace

bool EnsurePetVisible() {
    if (HWND hwnd = FindPetHwnd()) {
        // Only show — do NOT re-assert TOPMOST (interferes with Tauri window drag).
        if (!IsWindowVisible(hwnd)) {
            ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        }
        return true;
    }
    if (!LaunchPet()) return false;
    for (int i = 0; i < 40; ++i) {
        Sleep(50);
        if (FindPetHwnd()) return true;
    }
    return FindPetHwnd() != nullptr;
}

bool GetPetRect(RECT* out) {
    if (!out) return false;
    HWND hwnd = FindPetHwnd();
    if (!hwnd) return false;
    return GetWindowRect(hwnd, out) == TRUE;
}

Character GetActiveCharacter() {
    wchar_t appdata[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"APPDATA", appdata, MAX_PATH) == 0) return Character::Yier;
    const std::wstring path = std::wstring(appdata) + L"\\local.yierbubu.app\\desktop.json";
    const std::string json = ReadUtf8File(path);
    // Prefer exact UTF-8 for 布布 / 一二.
    if (json.find("\"character\":\"\xE5\xB8\x83\xE5\xB8\x83\"") != std::string::npos) {
        return Character::Bubu;
    }
    if (json.find("\"character\":\"\xE4\xB8\x80\xE4\xBA\x8C\"") != std::string::npos) {
        return Character::Yier;
    }
    // ASCII fallback if file was rewritten
    if (json.find("\"character\":\"Bubu\"") != std::string::npos ||
        json.find("\"character\":\"bubu\"") != std::string::npos) {
        return Character::Bubu;
    }
    return Character::Yier;
}

POINT AnchorBesidePetOrCaret(POINT caret, int candidateWidth, int candidateHeight) {
    // Follow caret like Microsoft Pinyin — do not stick to the desktop pet.
    POINT pt = caret;
    if (pt.x <= 0 && pt.y <= 0) GetCursorPos(&pt);
    pt.y += 4; // slightly below caret / composition line

    const int screenW = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int screenH = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    const int originX = GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int originY = GetSystemMetrics(SM_YVIRTUALSCREEN);

    if (pt.x + candidateWidth > originX + screenW - 4)
        pt.x = originX + screenW - candidateWidth - 4;
    if (pt.x < originX + 4) pt.x = originX + 4;
    if (pt.y + candidateHeight > originY + screenH - 4)
        pt.y = pt.y - candidateHeight - 8; // flip above caret if near bottom
    if (pt.y < originY + 4) pt.y = originY + 4;
    return pt;
}

} // namespace PetBridge
