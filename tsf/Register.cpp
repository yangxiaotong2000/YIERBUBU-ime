#include "Guid.h"
#include "TextService.h"

#include <msctf.h>
#include <string>

namespace {

std::wstring ModulePath() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(GetModuleInstance(), path, MAX_PATH);
    return path;
}

void LogHr(const wchar_t* step, HRESULT hr) {
    wchar_t line[256];
    wsprintfW(line, L"[yierbubu_ime] %s hr=0x%08X\n", step, hr);
    OutputDebugStringW(line);

    std::wstring logPath = ModulePath();
    const size_t slash = logPath.find_last_of(L"\\/");
    if (slash != std::wstring::npos) logPath.resize(slash + 1);
    logPath += L"register_log.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, logPath.c_str(), L"a+, ccs=UTF-8") == 0 && f) {
        fputws(line, f);
        fclose(f);
    }
}

HRESULT RegisterProfiles() {
    const std::wstring path = ModulePath();
    if (path.empty()) return HRESULT_FROM_WIN32(ERROR_MOD_NOT_FOUND);

    // Prefer modern profile manager (Win8+).
    // Re-register: drop existing profile first so DLL path refreshes; E_FAIL = already there.
    ITfInputProcessorProfileMgr* mgr = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_TF_InputProcessorProfiles, nullptr, CLSCTX_INPROC_SERVER,
        IID_ITfInputProcessorProfileMgr, (void**)&mgr);
    LogHr(L"CoCreate ProfileMgr", hr);
    if (SUCCEEDED(hr) && mgr) {
        mgr->UnregisterProfile(
            CLSID_YierbubuTextService, TEXTSERVICE_LANGID, GUID_YierbubuProfile, 0);
        hr = mgr->RegisterProfile(
            CLSID_YierbubuTextService,
            TEXTSERVICE_LANGID,
            GUID_YierbubuProfile,
            TEXTSERVICE_DESC,
            static_cast<ULONG>(wcslen(TEXTSERVICE_DESC)),
            path.c_str(),
            static_cast<ULONG>(path.size()),
            0,          // uIconIndex
            nullptr,    // hklSubstitute
            0,          // dwPreferredLayout
            TRUE,       // enabled by default
            0);         // dwFlags
        LogHr(L"RegisterProfile", hr);
        mgr->Release();
        if (SUCCEEDED(hr) || hr == E_FAIL) return S_OK;
    }

    // Fallback: classic ITfInputProcessorProfiles.
    ITfInputProcessorProfiles* profiles = nullptr;
    hr = CoCreateInstance(CLSID_TF_InputProcessorProfiles, nullptr,
        CLSCTX_INPROC_SERVER, IID_ITfInputProcessorProfiles, (void**)&profiles);
    LogHr(L"CoCreate Profiles", hr);
    if (FAILED(hr)) return hr;

    hr = profiles->Register(CLSID_YierbubuTextService);
    LogHr(L"Profiles::Register", hr);
    if (SUCCEEDED(hr) || hr == E_FAIL) {
        // E_FAIL can mean already registered; still try AddLanguageProfile.
        const HRESULT addHr = profiles->AddLanguageProfile(
            CLSID_YierbubuTextService,
            TEXTSERVICE_LANGID,
            GUID_YierbubuProfile,
            TEXTSERVICE_DESC,
            static_cast<ULONG>(wcslen(TEXTSERVICE_DESC)),
            path.c_str(),
            static_cast<ULONG>(path.size()),
            0);
        LogHr(L"AddLanguageProfile", addHr);
        profiles->EnableLanguageProfile(
            CLSID_YierbubuTextService,
            TEXTSERVICE_LANGID,
            GUID_YierbubuProfile,
            TRUE);
        // Already-registered profile still counts as success for reinstall.
        if (SUCCEEDED(addHr) || addHr == E_FAIL || hr == E_FAIL) {
            hr = S_OK;
        } else if (SUCCEEDED(hr)) {
            hr = addHr;
        }
    }
    profiles->Release();
    return hr;
}

HRESULT UnregisterProfiles() {
    ITfInputProcessorProfileMgr* mgr = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_TF_InputProcessorProfiles, nullptr, CLSCTX_INPROC_SERVER,
            IID_ITfInputProcessorProfileMgr, (void**)&mgr)) && mgr) {
        mgr->UnregisterProfile(
            CLSID_YierbubuTextService,
            TEXTSERVICE_LANGID,
            GUID_YierbubuProfile,
            0);
        mgr->Release();
    }

    ITfInputProcessorProfiles* profiles = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_TF_InputProcessorProfiles, nullptr,
            CLSCTX_INPROC_SERVER, IID_ITfInputProcessorProfiles, (void**)&profiles)) && profiles) {
        profiles->Unregister(CLSID_YierbubuTextService);
        profiles->Release();
    }
    return S_OK;
}

HRESULT RegisterCategories() {
    ITfCategoryMgr* mgr = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_TF_CategoryMgr, nullptr, CLSCTX_INPROC_SERVER,
        IID_ITfCategoryMgr, (void**)&mgr);
    LogHr(L"CoCreate CategoryMgr", hr);
    if (FAILED(hr)) return hr;
    hr = mgr->RegisterCategory(CLSID_YierbubuTextService, GUID_TFCAT_TIP_KEYBOARD, CLSID_YierbubuTextService);
    LogHr(L"RegisterCategory TIP_KEYBOARD", hr);
    mgr->Release();
    return hr;
}

HRESULT UnregisterCategories() {
    ITfCategoryMgr* mgr = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_TF_CategoryMgr, nullptr, CLSCTX_INPROC_SERVER,
        IID_ITfCategoryMgr, (void**)&mgr);
    if (FAILED(hr)) return hr;
    mgr->UnregisterCategory(CLSID_YierbubuTextService, GUID_TFCAT_TIP_KEYBOARD, CLSID_YierbubuTextService);
    mgr->Release();
    return S_OK;
}

HRESULT WriteClsid(HKEY root) {
    const std::wstring clsidKey = L"Software\\Classes\\CLSID\\{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}";
    const std::wstring path = ModulePath();
    HKEY key = nullptr;
    LONG err = RegCreateKeyExW(root, clsidKey.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr);
    if (err != ERROR_SUCCESS) return HRESULT_FROM_WIN32(err);
    RegSetValueExW(key, nullptr, 0, REG_SZ,
        (const BYTE*)TEXTSERVICE_DESC, (DWORD)((wcslen(TEXTSERVICE_DESC) + 1) * sizeof(wchar_t)));
    RegCloseKey(key);

    const std::wstring inproc = clsidKey + L"\\InProcServer32";
    err = RegCreateKeyExW(root, inproc.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr);
    if (err != ERROR_SUCCESS) return HRESULT_FROM_WIN32(err);
    RegSetValueExW(key, nullptr, 0, REG_SZ,
        (const BYTE*)path.c_str(), (DWORD)((path.size() + 1) * sizeof(wchar_t)));
    RegSetValueExW(key, L"ThreadingModel", 0, REG_SZ,
        (const BYTE*)TEXTSERVICE_MODEL, (DWORD)((wcslen(TEXTSERVICE_MODEL) + 1) * sizeof(wchar_t)));
    RegCloseKey(key);
    return S_OK;
}

HRESULT RegisterServer() {
    HRESULT hr = WriteClsid(HKEY_CURRENT_USER);
    if (SUCCEEDED(hr)) return hr;

    const std::wstring clsidKey = L"CLSID\\{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}";
    const std::wstring path = ModulePath();
    HKEY key = nullptr;
    LONG err = RegCreateKeyExW(HKEY_CLASSES_ROOT, clsidKey.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr);
    if (err != ERROR_SUCCESS) return HRESULT_FROM_WIN32(err);
    RegSetValueExW(key, nullptr, 0, REG_SZ,
        (const BYTE*)TEXTSERVICE_DESC, (DWORD)((wcslen(TEXTSERVICE_DESC) + 1) * sizeof(wchar_t)));
    RegCloseKey(key);

    const std::wstring inproc = clsidKey + L"\\InProcServer32";
    err = RegCreateKeyExW(HKEY_CLASSES_ROOT, inproc.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr);
    if (err != ERROR_SUCCESS) return HRESULT_FROM_WIN32(err);
    RegSetValueExW(key, nullptr, 0, REG_SZ,
        (const BYTE*)path.c_str(), (DWORD)((path.size() + 1) * sizeof(wchar_t)));
    RegSetValueExW(key, L"ThreadingModel", 0, REG_SZ,
        (const BYTE*)TEXTSERVICE_MODEL, (DWORD)((wcslen(TEXTSERVICE_MODEL) + 1) * sizeof(wchar_t)));
    RegCloseKey(key);
    return S_OK;
}

HRESULT UnregisterServer() {
    RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Classes\\CLSID\\{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}");
    RegDeleteTreeW(HKEY_CLASSES_ROOT, L"CLSID\\{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}");
    return S_OK;
}

} // namespace

STDAPI DllRegisterServer() {
    const HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool needUninit = (co == S_OK || co == S_FALSE);

    HRESULT hr = RegisterServer();
    LogHr(L"RegisterServer", hr);
    if (FAILED(hr)) {
        if (needUninit) CoUninitialize();
        return hr;
    }

    // Category / profile often return E_FAIL when already registered — treat as OK.
    const HRESULT catHr = RegisterCategories();
    LogHr(L"RegisterCategories", catHr);

    hr = RegisterProfiles();
    LogHr(L"RegisterProfiles", hr);
    if (hr == E_FAIL) hr = S_OK;
    if (FAILED(hr) && catHr == E_FAIL) hr = S_OK; // CLSID already written; tip may already exist

    if (needUninit) CoUninitialize();
    // CLSID write succeeded above; don't fail install solely on category E_FAIL.
    if (SUCCEEDED(hr)) return S_OK;
    if (catHr == E_FAIL) return S_OK;
    return hr;
}

STDAPI DllUnregisterServer() {
    const HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool needUninit = (co == S_OK || co == S_FALSE);
    UnregisterProfiles();
    UnregisterCategories();
    UnregisterServer();
    if (needUninit) CoUninitialize();
    return S_OK;
}
