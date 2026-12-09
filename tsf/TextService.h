#pragma once

#include <msctf.h>
#include <string>

#include "../engine/RimeEngine.h"
#include "../ui/CandidateWindow.h"

class TextService :
    public ITfTextInputProcessorEx,
    public ITfThreadMgrEventSink,
    public ITfKeyEventSink,
    public ITfTextEditSink,
    public ITfCompositionSink {
public:
    TextService();
    ~TextService();

    STDMETHODIMP QueryInterface(REFIID riid, void** ppvObj) override;
    STDMETHODIMP_(ULONG) AddRef() override;
    STDMETHODIMP_(ULONG) Release() override;

    STDMETHODIMP Activate(ITfThreadMgr* ptim, TfClientId tid) override;
    STDMETHODIMP ActivateEx(ITfThreadMgr* ptim, TfClientId tid, DWORD dwFlags) override;
    STDMETHODIMP Deactivate() override;

    STDMETHODIMP OnInitDocumentMgr(ITfDocumentMgr* pdim) override;
    STDMETHODIMP OnUninitDocumentMgr(ITfDocumentMgr* pdim) override;
    STDMETHODIMP OnSetFocus(ITfDocumentMgr* pdimFocus, ITfDocumentMgr* pdimPrevFocus) override;
    STDMETHODIMP OnPushContext(ITfContext* pic) override;
    STDMETHODIMP OnPopContext(ITfContext* pic) override;

    STDMETHODIMP OnSetFocus(BOOL fForeground) override;
    STDMETHODIMP OnTestKeyDown(ITfContext* pic, WPARAM wParam, LPARAM lParam, BOOL* pfEaten) override;
    STDMETHODIMP OnTestKeyUp(ITfContext* pic, WPARAM wParam, LPARAM lParam, BOOL* pfEaten) override;
    STDMETHODIMP OnKeyDown(ITfContext* pic, WPARAM wParam, LPARAM lParam, BOOL* pfEaten) override;
    STDMETHODIMP OnKeyUp(ITfContext* pic, WPARAM wParam, LPARAM lParam, BOOL* pfEaten) override;
    STDMETHODIMP OnPreservedKey(ITfContext* pic, REFGUID rguid, BOOL* pfEaten) override;

    STDMETHODIMP OnEndEdit(ITfContext* pic, TfEditCookie ecReadOnly, ITfEditRecord* pEditRecord) override;
    STDMETHODIMP OnCompositionTerminated(TfEditCookie ecWrite, ITfComposition* pComposition) override;

    ITfThreadMgr* thread_mgr() const { return thread_mgr_; }
    TfClientId client_id() const { return client_id_; }
    RimeEngine& engine() { return engine_; }
    CandidateWindow& candidate_window() { return candidate_window_; }
    ITfComposition* composition() const { return composition_; }
    void set_composition(ITfComposition* c) { composition_ = c; }
    bool english_mode() const { return english_mode_; }

    void UpdateCandidateUi(ITfContext* pic = nullptr);
    bool ResolveCandidateAnchor(ITfContext* pic, POINT* out);
    void ToggleEnglishMode(ITfContext* pic);
    HRESULT CommitAndClear(ITfContext* pic);
    HRESULT UpdateCompositionText(ITfContext* pic);

private:
    bool InitThreadMgrEventSink();
    void UninitThreadMgrEventSink();
    bool InitKeyEventSink();
    void UninitKeyEventSink();
    bool InitTextEditSink(ITfDocumentMgr* doc);
    void UninitTextEditSink();
    void SyncConversionCompartment();

    bool IsKeyEaten(WPARAM wParam) const;
    void HandleKey(ITfContext* pic, WPARAM wParam, BOOL* pfEaten);
    bool IsPunctKey(WPARAM wParam) const;
    bool HandlePunct(ITfContext* pic, WPARAM wParam, BOOL* pfEaten);
    // Shift/Caps → Latin letter with case; leave to app (not Rime pinyin).
    static bool IsLatinCaseOverride();
    static bool IsLetterKey(WPARAM wParam);
    static bool IsNumpadKey(WPARAM wParam);
    static wchar_t NumpadChar(WPARAM wParam);
    static wchar_t CharFromVk(WPARAM wParam);
    void CommitRawText(ITfContext* pic, const std::wstring& text);

    LONG ref_ = 1;
    ITfThreadMgr* thread_mgr_ = nullptr;
    TfClientId client_id_ = TF_CLIENTID_NULL;
    DWORD thread_mgr_cookie_ = TF_INVALID_COOKIE;
    DWORD text_edit_cookie_ = TF_INVALID_COOKIE;
    ITfContext* text_edit_context_ = nullptr;
    ITfComposition* composition_ = nullptr;

    RimeEngine engine_;
    CandidateWindow candidate_window_;
    bool english_mode_ = false;
    bool shift_down_ = false;
    bool shift_used_as_modifier_ = false;
};

void SetModuleInstance(HINSTANCE inst);
HINSTANCE GetModuleInstance();
void DllAddRef();
void DllRelease();
