#include "Paths.h"

#include <windows.h>

#include <string>

namespace {

std::string WideToUtf8(const std::wstring& wide) {
    if (wide.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (n <= 1) return {};
    std::string out(static_cast<size_t>(n - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, out.data(), n, nullptr, nullptr);
    return out;
}

} // namespace

std::string GetImeDllDirectoryUtf8() {
    wchar_t path[MAX_PATH]{};
    HMODULE mod = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&GetImeDllDirectoryUtf8),
                            &mod)) {
        return {};
    }
    GetModuleFileNameW(mod, path, MAX_PATH);
    std::wstring w(path);
    const auto pos = w.find_last_of(L"\\/");
    if (pos != std::wstring::npos) w.resize(pos);
    return WideToUtf8(w);
}

std::string GetRimeSharedDataDirUtf8() {
    return GetImeDllDirectoryUtf8() + "\\rime_data";
}

std::string GetRimeUserDataDirUtf8() {
    // Override for tests: set YIERBUBU_IME_USER_DIR to an isolated folder.
    wchar_t override_dir[MAX_PATH]{};
    const DWORD n = GetEnvironmentVariableW(L"YIERBUBU_IME_USER_DIR", override_dir, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        CreateDirectoryW(override_dir, nullptr);
        return WideToUtf8(override_dir);
    }
    wchar_t appdata[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"APPDATA", appdata, MAX_PATH) == 0) return {};
    std::wstring w = std::wstring(appdata) + L"\\YIERBUBU-ime";
    CreateDirectoryW(w.c_str(), nullptr);
    return WideToUtf8(w);
}
