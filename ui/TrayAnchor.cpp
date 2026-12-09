#include "TrayAnchor.h"

// Full COM headers before UIA (WIN32_LEAN_AND_MEAN breaks UIAutomationCore.h alone).
#include <objbase.h>
#include <oleauto.h>
#include <UIAutomationClient.h>

#include <string>

#pragma comment(lib, "UIAutomationCore.lib")

namespace {

RECT g_cache{};
DWORD g_cache_tick = 0;

bool NameIsLanguageChip(const std::wstring& name) {
    if (name.empty()) return false;
    // System language / IME tray chip names (Win10/11).
    if (name.find(L"\u7b80\u4f53") != std::wstring::npos) return true;           // 简体
    if (name.find(L"\u4e2d\u6587") != std::wstring::npos) return true;             // 中文
    if (name.find(L"Chinese (Simplified)") != std::wstring::npos) return true;
    if (name.find(L"Chinese (Simplified, China)") != std::wstring::npos) return true;
    if (name.find(L"YIERBUBU") != std::wstring::npos) return true;
    if (name.find(L"\u8f93\u5165\u6307\u793a") != std::wstring::npos &&           // 输入指示
        (name.find(L"\u4e2d") != std::wstring::npos ||
         name.find(L"Chinese") != std::wstring::npos ||
         name.find(L"\u62fc") != std::wstring::npos)) { // 拼
        return true;
    }
    return false;
}

bool RectOk(const RECT& r) {
    const int w = r.right - r.left;
    const int h = r.bottom - r.top;
    return w >= 24 && w <= 200 && h >= 20 && h <= 96;
}

bool QueryViaUia(RECT* out) {
    HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (!taskbar || !out) return false;

    IUIAutomation* uia = nullptr;
    if (FAILED(CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER,
            IID_IUIAutomation, (void**)&uia)) || !uia) {
        return false;
    }

    bool ok = false;
    IUIAutomationElement* root = nullptr;
    if (SUCCEEDED(uia->ElementFromHandle(taskbar, &root)) && root) {
        IUIAutomationCondition* trueCond = nullptr;
        if (SUCCEEDED(uia->CreateTrueCondition(&trueCond)) && trueCond) {
            IUIAutomationElementArray* arr = nullptr;
            if (SUCCEEDED(root->FindAll(TreeScope_Descendants, trueCond, &arr)) && arr) {
                int n = 0;
                arr->get_Length(&n);
                // Prefer the rightmost matching language chip (closest to clock).
                RECT best{};
                bool have = false;
                for (int i = 0; i < n; ++i) {
                    IUIAutomationElement* el = nullptr;
                    if (FAILED(arr->GetElement(i, &el)) || !el) continue;

                    BSTR bname = nullptr;
                    el->get_CurrentName(&bname);
                    RECT r{};
                    el->get_CurrentBoundingRectangle(&r);
                    BSTR bid = nullptr;
                    el->get_CurrentAutomationId(&bid);

                    bool hit = false;
                    if (bname) {
                        std::wstring name(bname, SysStringLen(bname));
                        hit = NameIsLanguageChip(name);
                    }
                    // Fallback: SystemTrayIcon with language-like width near tray right.
                    if (!hit && bid) {
                        std::wstring id(bid, SysStringLen(bid));
                        if (id == L"SystemTrayIcon" && RectOk(r) && r.right - r.left >= 40 &&
                            r.right - r.left <= 90) {
                            // Could be clock/network; only accept if name hints input.
                            if (bname) {
                                std::wstring name(bname, SysStringLen(bname));
                                if (name.find(L"\u8f93\u5165") != std::wstring::npos || // 输入
                                    name.find(L"Input") != std::wstring::npos ||
                                    name.find(L"IME") != std::wstring::npos) {
                                    hit = true;
                                }
                            }
                        }
                    }

                    if (hit && RectOk(r)) {
                        if (!have || r.left > best.left) {
                            best = r;
                            have = true;
                        }
                    }

                    if (bname) SysFreeString(bname);
                    if (bid) SysFreeString(bid);
                    el->Release();
                }
                if (have) {
                    *out = best;
                    ok = true;
                }
                arr->Release();
            }
            trueCond->Release();
        }
        root->Release();
    }
    uia->Release();
    return ok;
}

} // namespace

bool FindSystemJiantiziRect(RECT* out) {
    if (!out) return false;
    *out = {};

    const DWORD now = GetTickCount();
    if (g_cache.right > g_cache.left && (now - g_cache_tick) < 1500) {
        *out = g_cache;
        return true;
    }

    if (!QueryViaUia(out)) return false;
    g_cache = *out;
    g_cache_tick = now;
    return true;
}

bool TrayAnchorHitsNotifyIcon(const RECT& rect) {
    HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (!taskbar) return false;

    IUIAutomation* uia = nullptr;
    if (FAILED(CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER,
            IID_IUIAutomation, (void**)&uia)) || !uia) {
        return false;
    }

    bool hit = false;
    IUIAutomationElement* root = nullptr;
    if (SUCCEEDED(uia->ElementFromHandle(taskbar, &root)) && root) {
        IUIAutomationCondition* trueCond = nullptr;
        if (SUCCEEDED(uia->CreateTrueCondition(&trueCond)) && trueCond) {
            IUIAutomationElementArray* arr = nullptr;
            if (SUCCEEDED(root->FindAll(TreeScope_Descendants, trueCond, &arr)) && arr) {
                int n = 0;
                arr->get_Length(&n);
                for (int i = 0; i < n && !hit; ++i) {
                    IUIAutomationElement* el = nullptr;
                    if (FAILED(arr->GetElement(i, &el)) || !el) continue;
                    BSTR bid = nullptr;
                    el->get_CurrentAutomationId(&bid);
                    RECT r{};
                    el->get_CurrentBoundingRectangle(&r);
                    bool isNotify = false;
                    if (bid) {
                        std::wstring id(bid, SysStringLen(bid));
                        // App tray icons use NotifyItemIcon; overflow uses SystemTrayIcon
                        // but we only treat NotifyItemIcon as blockers.
                        if (id == L"NotifyItemIcon") isNotify = true;
                        SysFreeString(bid);
                    }
                    el->Release();
                    if (!isNotify) continue;
                    RECT inter{};
                    if (IntersectRect(&inter, &rect, &r)) {
                        // Ignore tiny edge touches.
                        if ((inter.right - inter.left) >= 4 && (inter.bottom - inter.top) >= 4) {
                            hit = true;
                        }
                    }
                }
                arr->Release();
            }
            trueCond->Release();
        }
        root->Release();
    }
    uia->Release();
    return hit;
}
