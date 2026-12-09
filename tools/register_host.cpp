#include <windows.h>

#include <iostream>
#include <string>

using DllRegisterServerFn = HRESULT(STDAPICALLTYPE*)();

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) {
        std::wcerr << L"usage: register_host <dll> [--unregister]\n";
        return 1;
    }
    const wchar_t* dll = argv[1];
    const bool unreg = (argc >= 3 && wcscmp(argv[2], L"--unregister") == 0);

    // Ensure rime.dll (side-by-side with the IME) can be resolved.
    std::wstring dir(dll);
    const size_t slash = dir.find_last_of(L"\\/");
    if (slash != std::wstring::npos) {
        SetDllDirectoryW(dir.substr(0, slash).c_str());
        SetCurrentDirectoryW(dir.substr(0, slash).c_str());
    }

    HMODULE mod = LoadLibraryW(dll);
    if (!mod) {
        std::wcerr << L"LoadLibrary failed: " << GetLastError() << L"\n";
        return 1;
    }

    const char* name = unreg ? "DllUnregisterServer" : "DllRegisterServer";
    auto fn = reinterpret_cast<DllRegisterServerFn>(GetProcAddress(mod, name));
    if (!fn) {
        std::wcerr << L"GetProcAddress failed\n";
        FreeLibrary(mod);
        return 1;
    }

    const HRESULT hr = fn();
    std::wcout << name << L" -> 0x" << std::hex << hr << L"\n";

    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
            L"Software\\Classes\\CLSID\\{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}\\InProcServer32",
            0, KEY_READ, &key) == ERROR_SUCCESS) {
        wchar_t path[MAX_PATH]{};
        DWORD type = 0;
        DWORD size = sizeof(path);
        RegQueryValueExW(key, nullptr, nullptr, &type, reinterpret_cast<LPBYTE>(path), &size);
        std::wcout << L"HKCU InProcServer32=" << path << L"\n";
        RegCloseKey(key);
    } else {
        std::wcout << L"HKCU CLSID missing\n";
    }

    FreeLibrary(mod);
    return FAILED(hr) ? 2 : 0;
}
