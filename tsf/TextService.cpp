#include "TextService.h"
#include "EditSessions.h"
#include "Guid.h"
#include "../engine/Paths.h"
#include "../engine/PetBridge.h"

#include <windowsx.h>
#include <cwctype>

namespace {
HINSTANCE g_module = nullptr;
}

void SetModuleInstance(HINSTANCE inst) { g_module = inst; }
HINSTANCE GetModuleInstance() { return g_module; }

TextService::TextService() {
    DllAddRef();
}

TextService::~TextService() {
    Deactivate();
    DllRelease();
}

STDMETHODIMP TextService::QueryInterface(REFIID riid, void** ppvObj) {
    if (!ppvObj) return E_INVALIDARG;
    *ppvObj = nullptr;
    if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ITfTextInputProcessor)) {
        *ppvObj = static_cast<ITfTextInputProcessor*>(this);
    } else if (IsEqualIID(riid, IID_ITfTextInputProcessorEx)) {
        *ppvObj = static_cast<ITfTextInputProcessorEx*>(this);
    } else if (IsEqualIID(riid, IID_ITfThreadMgrEventSink)) {
        *ppvObj = static_cast<ITfThreadMgrEventSink*>(this);
    } else if (IsEqualIID(riid, IID_ITfKeyEventSink)) {
        *ppvObj = static_cast<ITfKeyEventSink*>(this);
    } else if (IsEqualIID(riid, IID_ITfTextEditSink)) {
        *ppvObj = static_cast<ITfTextEditSink*>(this);
    } else if (IsEqualIID(riid, IID_ITfCompositionSink)) {
        *ppvObj = static_cast<ITfCompositionSink*>(this);
    } else {
        return E_NOINTERFACE;
    }
    AddRef();
    return S_OK;
}

STDMETHODIMP_(ULONG) TextService::AddRef() { return InterlockedIncrement(&ref_); }
STDMETHODIMP_(ULONG) TextService::Release() {
    LONG v = InterlockedDecrement(&ref_);
    if (v == 0) delete this;
    return v;
}

STDMETHODIMP TextService::Activate(ITfThreadMgr* ptim, TfClientId tid) {
    return ActivateEx(ptim, tid, 0);
}

STDMETHODIMP TextService::ActivateEx(ITfThreadMgr* ptim, TfClientId tid, DWORD) {
    thread_mgr_ = ptim;
    thread_mgr_->AddRef();
    client_id_ = tid;

    if (!engine_.Init(GetRimeSharedDataDirUtf8(), GetRimeUserDataDirUtf8())) {
        Deactivate();
        return E_FAIL;
    }
    // Preview linkage: bring up 布布 when this IME becomes active.
    PetBridge::EnsurePetVisible();
    if (!candidate_window_.Create(GetModuleInstance())) {
        Deactivate();
        return E_FAIL;
    }

    SyncConversionCompartment();

    if (!InitThreadMgrEventSink()) {
        Deactivate();
        return E_FAIL;
    }
    if (!InitKeyEventSink()) {
        Deactivate();
        return E_FAIL;
    }

    ITfDocumentMgr* focus = nullptr;
    if (SUCCEEDED(thread_mgr_->GetFocus(&focus)) && focus) {
        InitTextEditSink(focus);
        focus->Release();
    }
    return S_OK;
}

STDMETHODIMP TextService::Deactivate() {
    engine_.Clear();
    engine_.Shutdown();
    candidate_window_.Hide();
    candidate_window_.Destroy();

    if (composition_) {
        composition_->Release();
        composition_ = nullptr;
    }
    UninitTextEditSink();
    UninitKeyEventSink();
    UninitThreadMgrEventSink();
    if (thread_mgr_) {
        thread_mgr_->Release();
        thread_mgr_ = nullptr;
    }
    client_id_ = TF_CLIENTID_NULL;
    return S_OK;
}

bool TextService::InitThreadMgrEventSink() {
    ITfSource* source = nullptr;
    if (FAILED(thread_mgr_->QueryInterface(IID_ITfSource, (void**)&source))) return false;
    const HRESULT hr = source->AdviseSink(IID_ITfThreadMgrEventSink,
        static_cast<ITfThreadMgrEventSink*>(this), &thread_mgr_cookie_);
    source->Release();
    return SUCCEEDED(hr);
}

void TextService::UninitThreadMgrEventSink() {
    if (!thread_mgr_ || thread_mgr_cookie_ == TF_INVALID_COOKIE) return;
    ITfSource* source = nullptr;
    if (SUCCEEDED(thread_mgr_->QueryInterface(IID_ITfSource, (void**)&source))) {
        source->UnadviseSink(thread_mgr_cookie_);
        source->Release();
    }
    thread_mgr_cookie_ = TF_INVALID_COOKIE;
}

bool TextService::InitKeyEventSink() {
    ITfKeystrokeMgr* mgr = nullptr;
    if (FAILED(thread_mgr_->QueryInterface(IID_ITfKeystrokeMgr, (void**)&mgr))) return false;
    const HRESULT hr = mgr->AdviseKeyEventSink(client_id_, static_cast<ITfKeyEventSink*>(this), TRUE);
    mgr->Release();
    return SUCCEEDED(hr);
}

void TextService::UninitKeyEventSink() {
    if (!thread_mgr_) return;
    ITfKeystrokeMgr* mgr = nullptr;
    if (SUCCEEDED(thread_mgr_->QueryInterface(IID_ITfKeystrokeMgr, (void**)&mgr))) {
        mgr->UnadviseKeyEventSink(client_id_);
        mgr->Release();
    }
}

bool TextService::InitTextEditSink(ITfDocumentMgr* doc) {
    UninitTextEditSink();
    if (!doc) return true;
    ITfContext* ctx = nullptr;
    if (FAILED(doc->GetTop(&ctx)) || !ctx) return false;
    ITfSource* source = nullptr;
    bool ok = false;
    if (SUCCEEDED(ctx->QueryInterface(IID_ITfSource, (void**)&source))) {
        ok = SUCCEEDED(source->AdviseSink(IID_ITfTextEditSink,
            static_cast<ITfTextEditSink*>(this), &text_edit_cookie_));
        source->Release();
    }
    if (ok) {
        text_edit_context_ = ctx;
    } else {
        ctx->Release();
        text_edit_cookie_ = TF_INVALID_COOKIE;
    }
    return ok;
}

void TextService::UninitTextEditSink() {
    if (text_edit_context_ && text_edit_cookie_ != TF_INVALID_COOKIE) {
        ITfSource* source = nullptr;
        if (SUCCEEDED(text_edit_context_->QueryInterface(IID_ITfSource, (void**)&source))) {
            source->UnadviseSink(text_edit_cookie_);
            source->Release();
        }
    }
    if (text_edit_context_) {
        text_edit_context_->Release();
        text_edit_context_ = nullptr;
    }
    text_edit_cookie_ = TF_INVALID_COOKIE;
}

STDMETHODIMP TextService::OnInitDocumentMgr(ITfDocumentMgr*) { return S_OK; }
STDMETHODIMP TextService::OnUninitDocumentMgr(ITfDocumentMgr*) { return S_OK; }
STDMETHODIMP TextService::OnPushContext(ITfContext*) { return S_OK; }
STDMETHODIMP TextService::OnPopContext(ITfContext*) { return S_OK; }

STDMETHODIMP TextService::OnSetFocus(ITfDocumentMgr* focus, ITfDocumentMgr*) {
    InitTextEditSink(focus);
    return S_OK;
}

STDMETHODIMP TextService::OnSetFocus(BOOL) { return S_OK; }

bool TextService::IsPunctKey(WPARAM wParam) const {
    switch (wParam) {
    case VK_OEM_1:      // ; :
    case VK_OEM_2:      // / ?
    case VK_OEM_3:      // ` ~
    case VK_OEM_4:      // [ {
    case VK_OEM_5:      // \ |
    case VK_OEM_6:      // ] }
    case VK_OEM_7:      // ' "
    case VK_OEM_COMMA:  // , <
    case VK_OEM_PERIOD: // . >
    case VK_OEM_MINUS:  // - _
    case VK_OEM_PLUS:   // = +
        return true;
    default:
        break;
    }
    // Shift+digit → !@#$%^&*()
    if (wParam >= '0' && wParam <= '9' && (GetKeyState(VK_SHIFT) & 0x8000)) return true;
    return false;
}

wchar_t TextService::CharFromVk(WPARAM wParam) {
    BYTE state[256];
    if (!GetKeyboardState(state)) return 0;
    WCHAR buf[8]{};
    const UINT sc = MapVirtualKeyW(static_cast<UINT>(wParam), MAPVK_VK_TO_VSC);
    int n = ToUnicode(static_cast<UINT>(wParam), sc, state, buf, 8, 0);
    if (n < 0) {
        // Dead key — flush and retry.
        ToUnicode(static_cast<UINT>(wParam), sc, state, buf, 8, 0);
        n = ToUnicode(static_cast<UINT>(wParam), sc, state, buf, 8, 0);
    }
    if (n >= 1) return buf[0];
    return 0;
}

bool TextService::IsLetterKey(WPARAM wParam) {
    return (wParam >= 'A' && wParam <= 'Z') || (wParam >= 'a' && wParam <= 'z');
}

bool TextService::IsLatinCaseOverride() {
    // Caps Lock on, or Shift held → type Latin with case (not pinyin).
    if (GetKeyState(VK_CAPITAL) & 1) return true;
    if (GetKeyState(VK_SHIFT) & 0x8000) return true;
    return false;
}

bool TextService::IsNumpadKey(WPARAM wParam) {
    if (wParam >= VK_NUMPAD0 && wParam <= VK_NUMPAD9) return true;
    switch (wParam) {
    case VK_DECIMAL:
    case VK_ADD:
    case VK_SUBTRACT:
    case VK_MULTIPLY:
    case VK_DIVIDE:
        return true;
    default:
        return false;
    }
}

wchar_t TextService::NumpadChar(WPARAM wParam) {
    if (wParam >= VK_NUMPAD0 && wParam <= VK_NUMPAD9) {
        return static_cast<wchar_t>(L'0' + (wParam - VK_NUMPAD0));
    }
    switch (wParam) {
    case VK_DECIMAL: return L'.';
    case VK_ADD: return L'+';
    case VK_SUBTRACT: return L'-';
    case VK_MULTIPLY: return L'*';
    case VK_DIVIDE: return L'/';
    default: return 0;
    }
}

void TextService::CommitRawText(ITfContext* pic, const std::wstring& text) {
    if (!pic || text.empty()) return;
    auto* session = new UpdateCompositionEditSession(this, pic, text.c_str(), true);
    HRESULT hr = S_OK;
    pic->RequestEditSession(client_id_, session, TF_ES_SYNC | TF_ES_READWRITE, &hr);
    session->Release();
}

bool TextService::IsKeyEaten(WPARAM wParam) const {
    // Never intercept Ctrl/Alt/Win chords (copy/paste, app shortcuts, etc.).
    // Note: Shift alone is handled on key-up for CN/EN toggle.
    if ((GetKeyState(VK_CONTROL) & 0x8000) ||
        (GetKeyState(VK_MENU) & 0x8000) ||
        (GetKeyState(VK_LWIN) & 0x8000) ||
        (GetKeyState(VK_RWIN) & 0x8000)) {
        return false;
    }

    if (english_mode_) return false;

    // Letters (incl. Shift/Caps Latin) are handled by us so case is correct.
    if (IsLetterKey(wParam)) return true;

    // Numpad digits/ops → always handled in CN mode (type Arabic numerals).
    if (IsNumpadKey(wParam)) return true;

    // Chinese punctuation even when not composing (，。？！ etc.).
    if (IsPunctKey(wParam)) return true;

    if (engine_.composing()) {
        if (wParam == VK_SPACE || wParam == VK_RETURN || wParam == VK_BACK ||
            wParam == VK_ESCAPE || wParam == VK_DELETE)
            return true;
        if (wParam == VK_LEFT || wParam == VK_RIGHT || wParam == VK_UP || wParam == VK_DOWN)
            return true;
        if (wParam == VK_PRIOR || wParam == VK_NEXT) return true;
        if (wParam == VK_HOME || wParam == VK_END) return true;
        if (wParam >= '0' && wParam <= '9') return true;
    }
    return false;
}

STDMETHODIMP TextService::OnTestKeyDown(ITfContext*, WPARAM wParam, LPARAM, BOOL* pfEaten) {
    *pfEaten = IsKeyEaten(wParam) ? TRUE : FALSE;
    return S_OK;
}

STDMETHODIMP TextService::OnTestKeyUp(ITfContext*, WPARAM wParam, LPARAM, BOOL* pfEaten) {
    // Eat lone Shift release so apps don't see a dangling shift when we toggle CN/EN.
    *pfEaten = (wParam == VK_SHIFT && shift_down_ && !shift_used_as_modifier_) ? TRUE : FALSE;
    return S_OK;
}

STDMETHODIMP TextService::OnKeyUp(ITfContext* pic, WPARAM wParam, LPARAM, BOOL* pfEaten) {
    *pfEaten = FALSE;
    if (wParam != VK_SHIFT) return S_OK;

    const bool toggle = shift_down_ && !shift_used_as_modifier_;
    shift_down_ = false;
    shift_used_as_modifier_ = false;
    if (!toggle || !pic) return S_OK;

    ToggleEnglishMode(pic);
    *pfEaten = TRUE;
    return S_OK;
}

STDMETHODIMP TextService::OnPreservedKey(ITfContext*, REFGUID, BOOL* pfEaten) {
    *pfEaten = FALSE;
    return S_OK;
}

STDMETHODIMP TextService::OnKeyDown(ITfContext* pic, WPARAM wParam, LPARAM, BOOL* pfEaten) {
    *pfEaten = FALSE;
    HandleKey(pic, wParam, pfEaten);
    return S_OK;
}

bool TextService::HandlePunct(ITfContext* pic, WPARAM wParam, BOOL* pfEaten) {
    if (!pic || !IsPunctKey(wParam)) return false;
    const wchar_t ch = CharFromVk(wParam);
    if (!ch || ch == L' ' || iswalnum(ch)) return false;
    // Only feed printable ASCII punctuation into Rime.
    if (ch < 33 || ch > 126) return false;

    engine_.PushKey(static_cast<int>(ch));
    *pfEaten = TRUE;

    if (!engine_.last_commit().empty()) {
        CommitAndClear(pic);
        UpdateCandidateUi(pic);
        return true;
    }
    if (engine_.composing()) {
        UpdateCompositionText(pic);
        UpdateCandidateUi(pic);
        return true;
    }
    return true;
}

void TextService::HandleKey(ITfContext* pic, WPARAM wParam, BOOL* pfEaten) {
    if (!pic) return;

    if (wParam == VK_SHIFT) {
        shift_down_ = true;
        shift_used_as_modifier_ = false;
        return;
    }
    if (shift_down_) shift_used_as_modifier_ = true;

    // Ctrl/Alt/Win chords must reach the app (Ctrl+C/V etc.).
    if ((GetKeyState(VK_CONTROL) & 0x8000) ||
        (GetKeyState(VK_MENU) & 0x8000) ||
        (GetKeyState(VK_LWIN) & 0x8000) ||
        (GetKeyState(VK_RWIN) & 0x8000)) {
        return;
    }

    if (english_mode_) return;

    // Numpad: always type Arabic digits/ops (main-row 1-9 still select candidates).
    // NumLock off → Windows sends arrows/Home/etc., not VK_NUMPAD*, so those fall through.
    if (IsNumpadKey(wParam)) {
        const wchar_t ch = NumpadChar(wParam);
        if (!ch) return;
        if (engine_.composing()) {
            engine_.Escape();
            UpdateCompositionText(pic);
        }
        CommitRawText(pic, std::wstring(1, ch));
        *pfEaten = TRUE;
        UpdateCandidateUi(pic);
        return;
    }

    if (IsLetterKey(wParam)) {
        // Caps Lock or Shift+letter → commit Latin with correct case (not pinyin).
        if (IsLatinCaseOverride()) {
            if (engine_.composing()) {
                engine_.Escape();
                UpdateCompositionText(pic);
            }
            const bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            const bool caps = (GetKeyState(VK_CAPITAL) & 1) != 0;
            wchar_t ch = static_cast<wchar_t>(towlower(static_cast<wint_t>(wParam)));
            if (caps ^ shift) ch = static_cast<wchar_t>(towupper(static_cast<wint_t>(ch)));
            CommitRawText(pic, std::wstring(1, ch));
            *pfEaten = TRUE;
            UpdateCandidateUi(pic);
            return;
        }
        const wchar_t ch = static_cast<wchar_t>(wParam);
        if (!engine_.PushLetter(ch)) return;
        *pfEaten = TRUE;
        UpdateCompositionText(pic);
        UpdateCandidateUi(pic);
        return;
    }

    if (!engine_.composing()) {
        HandlePunct(pic, wParam, pfEaten);
        return;
    }

    // Microsoft-style navigation while composing.
    if (wParam == VK_LEFT) {
        engine_.MoveCaret(-1);
        *pfEaten = TRUE;
        UpdateCompositionText(pic);
        UpdateCandidateUi(pic);
        return;
    }
    if (wParam == VK_RIGHT) {
        engine_.MoveCaret(1);
        *pfEaten = TRUE;
        UpdateCompositionText(pic);
        UpdateCandidateUi(pic);
        return;
    }
    if (wParam == VK_UP) {
        engine_.MoveCandidate(-1);
        *pfEaten = TRUE;
        UpdateCandidateUi(pic);
        return;
    }
    if (wParam == VK_DOWN) {
        engine_.MoveCandidate(1);
        *pfEaten = TRUE;
        UpdateCandidateUi(pic);
        return;
    }
    // Page: PgUp/PgDn and unshifted -/= (Shift+-/_ and Shift+=/+ stay punctuation).
    const bool shiftHeld = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    if (wParam == VK_PRIOR || (wParam == VK_OEM_MINUS && !shiftHeld)) {
        engine_.ChangePage(-1);
        *pfEaten = TRUE;
        UpdateCandidateUi(pic);
        return;
    }
    if (wParam == VK_NEXT || (wParam == VK_OEM_PLUS && !shiftHeld)) {
        engine_.ChangePage(1);
        *pfEaten = TRUE;
        UpdateCandidateUi(pic);
        return;
    }
    // Other punct while composing → Rime (often commits + Chinese punct).
    if (IsPunctKey(wParam)) {
        HandlePunct(pic, wParam, pfEaten);
        return;
    }
    if (wParam == VK_BACK) {
        engine_.Backspace();
        *pfEaten = TRUE;
        UpdateCompositionText(pic);
        UpdateCandidateUi(pic);
        return;
    }
    if (wParam == VK_DELETE) {
        engine_.DeleteForward();
        *pfEaten = TRUE;
        UpdateCompositionText(pic);
        UpdateCandidateUi(pic);
        return;
    }
    if (wParam == VK_HOME) {
        engine_.CaretHome();
        *pfEaten = TRUE;
        UpdateCompositionText(pic);
        UpdateCandidateUi(pic);
        return;
    }
    if (wParam == VK_END) {
        engine_.CaretEnd();
        *pfEaten = TRUE;
        UpdateCompositionText(pic);
        UpdateCandidateUi(pic);
        return;
    }
    if (wParam == VK_ESCAPE) {
        engine_.Escape();
        *pfEaten = TRUE;
        UpdateCompositionText(pic);
        UpdateCandidateUi(pic);
        return;
    }
    if (wParam == VK_SPACE) {
        if (engine_.ConfirmFirst()) {
            *pfEaten = TRUE;
            CommitAndClear(pic);
            UpdateCandidateUi(pic);
        } else {
            *pfEaten = TRUE;
        }
        return;
    }
    if (wParam == VK_RETURN) {
        // Microsoft-style: Enter commits raw pinyin/ASCII, not the Chinese candidate.
        *pfEaten = TRUE;
        if (engine_.ConfirmRaw()) {
            CommitAndClear(pic);
        } else if (engine_.composing()) {
            const std::wstring raw = engine_.preedit();
            engine_.Escape();
            if (!raw.empty()) CommitRawText(pic, raw);
        }
        UpdateCandidateUi(pic);
        return;
    }
    // Main-row 1-9 select; 0 types digit (same idea as numpad).
    if (wParam == '0') {
        engine_.Escape();
        UpdateCompositionText(pic);
        CommitRawText(pic, L"0");
        *pfEaten = TRUE;
        UpdateCandidateUi(pic);
        return;
    }
    if (wParam >= '1' && wParam <= '9') {
        if (engine_.Select(static_cast<size_t>(wParam - '1'))) {
            *pfEaten = TRUE;
            CommitAndClear(pic);
            UpdateCandidateUi(pic);
        } else {
            *pfEaten = TRUE; // already claimed in IsKeyEaten
        }
        return;
    }
}

HRESULT TextService::UpdateCompositionText(ITfContext* pic) {
    const std::wstring& text = engine_.preedit();
    // Avoid double write (Start then Update) — it confuses caret in some hosts (e.g. Cursor).
    if (!composition_) {
        if (text.empty()) return S_OK;
        auto* session = new StartCompositionEditSession(this, pic);
        HRESULT hr = S_OK;
        pic->RequestEditSession(client_id_, session, TF_ES_SYNC | TF_ES_READWRITE, &hr);
        session->Release();
        return hr;
    }
    auto* session = new UpdateCompositionEditSession(this, pic, text.c_str(), false);
    HRESULT hr = S_OK;
    pic->RequestEditSession(client_id_, session, TF_ES_SYNC | TF_ES_READWRITE, &hr);
    session->Release();
    return hr;
}

HRESULT TextService::CommitAndClear(ITfContext* pic) {
    const std::wstring commit = engine_.last_commit();
    auto* session = new UpdateCompositionEditSession(this, pic, commit.c_str(), true);
    HRESULT hr = S_OK;
    pic->RequestEditSession(client_id_, session, TF_ES_SYNC | TF_ES_READWRITE, &hr);
    session->Release();
    // 若还有剩余拼音，继续显示
    if (engine_.composing()) {
        UpdateCompositionText(pic);
    }
    return hr;
}

void TextService::SyncConversionCompartment() {
    if (!thread_mgr_) return;
    ITfCompartmentMgr* mgr = nullptr;
    if (FAILED(thread_mgr_->QueryInterface(IID_ITfCompartmentMgr, (void**)&mgr)) || !mgr) return;
    ITfCompartment* comp = nullptr;
    if (SUCCEEDED(mgr->GetCompartment(GUID_COMPARTMENT_KEYBOARD_INPUTMODE_CONVERSION, &comp)) && comp) {
        VARIANT var;
        VariantInit(&var);
        var.vt = VT_I4;
        var.lVal = english_mode_
            ? static_cast<LONG>(TF_CONVERSIONMODE_ALPHANUMERIC)
            : static_cast<LONG>(TF_CONVERSIONMODE_NATIVE);
        comp->SetValue(client_id_, &var);
        comp->Release();
    }
    mgr->Release();
}

void TextService::ToggleEnglishMode(ITfContext* pic) {
    english_mode_ = !english_mode_;
    engine_.SetAsciiMode(english_mode_);
    // English mode → ASCII punct; Chinese mode → ，。？！
    engine_.SetAsciiPunct(english_mode_);
    if (english_mode_) {
        engine_.Clear();
        if (pic) {
            auto* session = new UpdateCompositionEditSession(this, pic, L"", false);
            HRESULT hr = S_OK;
            pic->RequestEditSession(client_id_, session, TF_ES_SYNC | TF_ES_READWRITE, &hr);
            session->Release();
        }
    }
    SyncConversionCompartment();
    UpdateCandidateUi(pic);
}

bool TextService::ResolveCandidateAnchor(ITfContext* pic, POINT* out) {
    if (!out) return false;
    out->x = 0;
    out->y = 0;

    // 1) TSF GetTextExt on composition/selection — correct in Chrome/Edge etc.
    if (pic) {
        RECT rc{};
        BOOL ok = FALSE;
        auto* session = new GetTextExtentEditSession(this, pic, &rc, &ok);
        HRESULT hr = S_OK;
        pic->RequestEditSession(client_id_, session, TF_ES_SYNC | TF_ES_READ, &hr);
        session->Release();
        if (ok && !IsRectEmpty(&rc)) {
            out->x = rc.left;
            out->y = rc.bottom;
            return true;
        }
    }

    // 2) GUI caret rect (classic Win32 edits)
    HWND focus = GetFocus();
    if (focus) {
        GUITHREADINFO gi{sizeof(gi)};
        const DWORD tid = GetWindowThreadProcessId(focus, nullptr);
        if (GetGUIThreadInfo(tid, &gi) && gi.hwndCaret && !IsRectEmpty(&gi.rcCaret)) {
            out->x = gi.rcCaret.left;
            out->y = gi.rcCaret.bottom;
            ClientToScreen(gi.hwndCaret, out);
            return true;
        }
        POINT pt{};
        if (GetCaretPos(&pt) && (pt.x > 0 || pt.y > 0)) {
            ClientToScreen(focus, &pt);
            *out = pt;
            return true;
        }
    }

    GetCursorPos(out);
    return false;
}

void TextService::UpdateCandidateUi(ITfContext* pic) {
    if (!engine_.composing()) {
        candidate_window_.Hide();
        return;
    }
    if (!pic) pic = text_edit_context_;
    POINT pt{};
    ResolveCandidateAnchor(pic, &pt);
    candidate_window_.Show(
        engine_.preedit(), engine_.candidates(), engine_.highlighted(), english_mode_, pt);
}

STDMETHODIMP TextService::OnEndEdit(ITfContext*, TfEditCookie, ITfEditRecord*) { return S_OK; }

STDMETHODIMP TextService::OnCompositionTerminated(TfEditCookie, ITfComposition* pComposition) {
    if (composition_ == pComposition) {
        composition_->Release();
        composition_ = nullptr;
    }
    engine_.Clear();
    candidate_window_.Hide();
    return S_OK;
}
