#include "EditSessions.h"
#include "TextService.h"

#include <string>

namespace {
HRESULT InsertTextAtSelection(TfEditCookie ec, ITfContext* context, const wchar_t* text, ITfRange** range_out) {
    ITfInsertAtSelection* insert = nullptr;
    HRESULT hr = context->QueryInterface(IID_ITfInsertAtSelection, (void**)&insert);
    if (FAILED(hr)) return hr;

    ITfRange* range = nullptr;
    hr = insert->InsertTextAtSelection(ec, 0, text, (LONG)wcslen(text), &range);
    insert->Release();
    if (FAILED(hr)) return hr;
    if (range_out) {
        *range_out = range;
    } else if (range) {
        range->Release();
    }
    return S_OK;
}

// Clone before Collapse — never shrink the composition range itself.
// Always place a caret (not a selection block) after the text.
HRESULT SetCaretToRangeEnd(TfEditCookie ec, ITfContext* context, ITfRange* range) {
    if (!context || !range) return E_INVALIDARG;
    ITfRange* caret = nullptr;
    HRESULT hr = range->Clone(&caret);
    if (FAILED(hr) || !caret) return hr;
    hr = caret->Collapse(ec, TF_ANCHOR_END);
    if (SUCCEEDED(hr)) {
        TF_SELECTION sel{};
        sel.range = caret;
        sel.style.ase = TF_AE_NONE;
        sel.style.fInterimChar = FALSE;
        hr = context->SetSelection(ec, 1, &sel);
    }
    caret->Release();
    return hr;
}
} // namespace

StartCompositionEditSession::StartCompositionEditSession(TextService* service, ITfContext* context)
    : service_(service), context_(context) {
    context_->AddRef();
}

StartCompositionEditSession::~StartCompositionEditSession() {
    if (context_) context_->Release();
}

STDMETHODIMP StartCompositionEditSession::QueryInterface(REFIID riid, void** ppvObj) {
    if (ppvObj == nullptr) return E_INVALIDARG;
    *ppvObj = nullptr;
    if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ITfEditSession)) {
        *ppvObj = static_cast<ITfEditSession*>(this);
        AddRef();
        return S_OK;
    }
    return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) StartCompositionEditSession::AddRef() { return ++ref_; }
STDMETHODIMP_(ULONG) StartCompositionEditSession::Release() {
    const LONG v = --ref_;
    if (v == 0) delete this;
    return v;
}

STDMETHODIMP StartCompositionEditSession::DoEditSession(TfEditCookie ec) {
    ITfRange* range = nullptr;
    HRESULT hr = InsertTextAtSelection(ec, context_, service_->engine().preedit().c_str(), &range);
    if (FAILED(hr) || !range) return hr;

    ITfContextComposition* ctxComp = nullptr;
    hr = context_->QueryInterface(IID_ITfContextComposition, (void**)&ctxComp);
    if (SUCCEEDED(hr)) {
        ITfComposition* composition = nullptr;
        hr = ctxComp->StartComposition(ec, range, service_, &composition);
        ctxComp->Release();
        if (SUCCEEDED(hr) && composition) {
            service_->set_composition(composition);
        }
    }
    SetCaretToRangeEnd(ec, context_, range);
    range->Release();
    return S_OK;
}

UpdateCompositionEditSession::UpdateCompositionEditSession(
    TextService* service, ITfContext* context, const wchar_t* text, bool commit)
    : service_(service), context_(context), text_(text ? text : L""), commit_(commit) {
    context_->AddRef();
}

UpdateCompositionEditSession::~UpdateCompositionEditSession() {
    if (context_) context_->Release();
}

STDMETHODIMP UpdateCompositionEditSession::QueryInterface(REFIID riid, void** ppvObj) {
    if (ppvObj == nullptr) return E_INVALIDARG;
    *ppvObj = nullptr;
    if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ITfEditSession)) {
        *ppvObj = static_cast<ITfEditSession*>(this);
        AddRef();
        return S_OK;
    }
    return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) UpdateCompositionEditSession::AddRef() { return ++ref_; }
STDMETHODIMP_(ULONG) UpdateCompositionEditSession::Release() {
    LONG v = --ref_;
    if (v == 0) delete this;
    return v;
}

STDMETHODIMP UpdateCompositionEditSession::DoEditSession(TfEditCookie ec) {
    ITfComposition* composition = service_->composition();
    if (!composition) {
        if (commit_ && !text_.empty()) {
            ITfRange* range = nullptr;
            if (SUCCEEDED(InsertTextAtSelection(ec, context_, text_.c_str(), &range)) && range) {
                SetCaretToRangeEnd(ec, context_, range);
                range->Release();
            }
        }
        return S_OK;
    }

    ITfRange* range = nullptr;
    if (FAILED(composition->GetRange(&range)) || !range) return E_FAIL;

    range->SetText(ec, 0, text_.c_str(), (LONG)text_.size());
    SetCaretToRangeEnd(ec, context_, range);

    if (commit_ || text_.empty()) {
        composition->EndComposition(ec);
        composition->Release();
        service_->set_composition(nullptr);
    }

    range->Release();
    return S_OK;
}

GetTextExtentEditSession::GetTextExtentEditSession(
    TextService* service, ITfContext* context, RECT* out, BOOL* ok)
    : service_(service), context_(context), out_(out), ok_(ok) {
    if (context_) context_->AddRef();
    if (ok_) *ok_ = FALSE;
}

GetTextExtentEditSession::~GetTextExtentEditSession() {
    if (context_) context_->Release();
}

STDMETHODIMP GetTextExtentEditSession::QueryInterface(REFIID riid, void** ppvObj) {
    if (ppvObj == nullptr) return E_INVALIDARG;
    *ppvObj = nullptr;
    if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ITfEditSession)) {
        *ppvObj = static_cast<ITfEditSession*>(this);
        AddRef();
        return S_OK;
    }
    return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) GetTextExtentEditSession::AddRef() { return ++ref_; }
STDMETHODIMP_(ULONG) GetTextExtentEditSession::Release() {
    const LONG v = --ref_;
    if (v == 0) delete this;
    return v;
}

STDMETHODIMP GetTextExtentEditSession::DoEditSession(TfEditCookie ec) {
    if (!context_ || !out_ || !ok_) return E_INVALIDARG;

    ITfContextView* view = nullptr;
    if (FAILED(context_->GetActiveView(&view)) || !view) return E_FAIL;

    ITfRange* range = nullptr;
    if (ITfComposition* composition = service_->composition()) {
        composition->GetRange(&range);
    }
    if (!range) {
        TF_SELECTION sel{};
        ULONG fetched = 0;
        if (SUCCEEDED(context_->GetSelection(ec, TF_DEFAULT_SELECTION, 1, &sel, &fetched)) &&
            fetched > 0) {
            range = sel.range;
        }
    }

    HRESULT hr = E_FAIL;
    if (range) {
        BOOL clipped = FALSE;
        hr = view->GetTextExt(ec, range, out_, &clipped);
        range->Release();
        if (SUCCEEDED(hr) && !IsRectEmpty(out_)) {
            *ok_ = TRUE;
            hr = S_OK;
        } else {
            hr = E_FAIL;
        }
    }
    view->Release();
    return hr;
}
