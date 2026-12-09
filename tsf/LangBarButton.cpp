#include "LangBarButton.h"

#include "Guid.h"
#include "TextService.h"

#include <olectl.h>
#include <oleauto.h>

namespace {
// {A1B2C3D4-E5F6-7890-ABCD-EF1234567890}
const GUID GUID_LangBar_Mode =
    {0xa1b2c3d4, 0xe5f6, 0x7890, {0xab, 0xcd, 0xef, 0x12, 0x34, 0x56, 0x78, 0x90}};
}

LangBarButton::LangBarButton(TextService* service) : service_(service) {}

LangBarButton::~LangBarButton() {
    RemoveFromLangBar();
    if (sink_) {
        sink_->Release();
        sink_ = nullptr;
    }
}

bool LangBarButton::AddToLangBar() {
    if (!service_ || !service_->thread_mgr() || added_) return added_;
    ITfLangBarItemMgr* mgr = nullptr;
    if (FAILED(service_->thread_mgr()->QueryInterface(IID_ITfLangBarItemMgr, (void**)&mgr))) {
        return false;
    }
    const HRESULT hr = mgr->AddItem(this);
    mgr->Release();
    added_ = SUCCEEDED(hr);
    return added_;
}

void LangBarButton::RemoveFromLangBar() {
    if (!added_ || !service_ || !service_->thread_mgr()) {
        added_ = false;
        return;
    }
    ITfLangBarItemMgr* mgr = nullptr;
    if (SUCCEEDED(service_->thread_mgr()->QueryInterface(IID_ITfLangBarItemMgr, (void**)&mgr))) {
        mgr->RemoveItem(this);
        mgr->Release();
    }
    added_ = false;
}

void LangBarButton::Refresh() {
    if (sink_) sink_->OnUpdate(TF_LBI_TEXT | TF_LBI_TOOLTIP | TF_LBI_STATUS);
}

STDMETHODIMP LangBarButton::QueryInterface(REFIID riid, void** ppvObj) {
    if (!ppvObj) return E_INVALIDARG;
    *ppvObj = nullptr;
    if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ITfLangBarItem) ||
        IsEqualIID(riid, IID_ITfLangBarItemButton)) {
        *ppvObj = static_cast<ITfLangBarItemButton*>(this);
    } else if (IsEqualIID(riid, IID_ITfSource)) {
        *ppvObj = static_cast<ITfSource*>(this);
    } else {
        return E_NOINTERFACE;
    }
    AddRef();
    return S_OK;
}

STDMETHODIMP_(ULONG) LangBarButton::AddRef() { return InterlockedIncrement(&ref_); }
STDMETHODIMP_(ULONG) LangBarButton::Release() {
    LONG v = InterlockedDecrement(&ref_);
    if (v == 0) delete this;
    return v;
}

STDMETHODIMP LangBarButton::GetInfo(TF_LANGBARITEMINFO* pInfo) {
    if (!pInfo) return E_INVALIDARG;
    pInfo->clsidService = CLSID_YierbubuTextService;
    pInfo->guidItem = GUID_LangBar_Mode;
    pInfo->dwStyle = TF_LBI_STYLE_BTN_BUTTON;
    pInfo->ulSort = 0;
    wcscpy_s(pInfo->szDescription, L"YIERBUBU \u4e2d/\u82f1");
    return S_OK;
}

STDMETHODIMP LangBarButton::GetStatus(DWORD* pdwStatus) {
    if (!pdwStatus) return E_INVALIDARG;
    *pdwStatus = 0;
    return S_OK;
}

STDMETHODIMP LangBarButton::Show(BOOL) { return E_NOTIMPL; }

STDMETHODIMP LangBarButton::GetTooltipString(BSTR* pbstrToolTip) {
    if (!pbstrToolTip) return E_INVALIDARG;
    const wchar_t* tip = (service_ && service_->english_mode())
        ? L"\u82f1\u6587\u6a21\u5f0f\uff08Shift \u5207\u6362\uff09"
        : L"\u4e2d\u6587\u6a21\u5f0f\uff08Shift \u5207\u6362\uff09";
    *pbstrToolTip = SysAllocString(tip);
    return *pbstrToolTip ? S_OK : E_OUTOFMEMORY;
}

STDMETHODIMP LangBarButton::OnClick(TfLBIClick click, POINT, const RECT*) {
    if (click == TF_LBI_CLK_LEFT && service_) {
        service_->ToggleEnglishMode(nullptr);
    }
    return S_OK;
}

STDMETHODIMP LangBarButton::InitMenu(ITfMenu*) { return E_NOTIMPL; }
STDMETHODIMP LangBarButton::OnMenuSelect(UINT) { return S_OK; }

STDMETHODIMP LangBarButton::GetIcon(HICON* phIcon) {
    if (!phIcon) return E_INVALIDARG;
    *phIcon = nullptr;
    return S_OK;
}

STDMETHODIMP LangBarButton::GetText(BSTR* pbstrText) {
    if (!pbstrText) return E_INVALIDARG;
    const wchar_t* text = (service_ && service_->english_mode()) ? L"\u82f1" : L"\u4e2d";
    *pbstrText = SysAllocString(text);
    return *pbstrText ? S_OK : E_OUTOFMEMORY;
}

STDMETHODIMP LangBarButton::AdviseSink(REFIID riid, IUnknown* punk, DWORD* pdwCookie) {
    if (!IsEqualIID(riid, IID_ITfLangBarItemSink)) return CONNECT_E_CANNOTCONNECT;
    if (sink_) return CONNECT_E_ADVISELIMIT;
    if (FAILED(punk->QueryInterface(IID_ITfLangBarItemSink, (void**)&sink_))) {
        return E_NOINTERFACE;
    }
    sink_cookie_ = 1;
    *pdwCookie = sink_cookie_;
    return S_OK;
}

STDMETHODIMP LangBarButton::UnadviseSink(DWORD dwCookie) {
    if (dwCookie != sink_cookie_ || !sink_) return CONNECT_E_NOCONNECTION;
    sink_->Release();
    sink_ = nullptr;
    sink_cookie_ = 0;
    return S_OK;
}
