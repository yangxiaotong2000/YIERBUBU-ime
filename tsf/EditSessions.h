#pragma once

#include <msctf.h>
#include <string>

class TextService;

class StartCompositionEditSession : public ITfEditSession {
public:
    StartCompositionEditSession(TextService* service, ITfContext* context);
    ~StartCompositionEditSession();
    STDMETHODIMP QueryInterface(REFIID riid, void** ppvObj) override;
    STDMETHODIMP_(ULONG) AddRef() override;
    STDMETHODIMP_(ULONG) Release() override;
    STDMETHODIMP DoEditSession(TfEditCookie ec) override;

private:
    LONG ref_ = 1;
    TextService* service_;
    ITfContext* context_;
};

class UpdateCompositionEditSession : public ITfEditSession {
public:
    UpdateCompositionEditSession(TextService* service, ITfContext* context, const wchar_t* text, bool commit);
    ~UpdateCompositionEditSession();
    STDMETHODIMP QueryInterface(REFIID riid, void** ppvObj) override;
    STDMETHODIMP_(ULONG) AddRef() override;
    STDMETHODIMP_(ULONG) Release() override;
    STDMETHODIMP DoEditSession(TfEditCookie ec) override;

private:
    LONG ref_ = 1;
    TextService* service_;
    ITfContext* context_;
    std::wstring text_;
    bool commit_;
};

// Read-only: composition/selection screen rect for candidate anchoring (Microsoft-style).
class GetTextExtentEditSession : public ITfEditSession {
public:
    GetTextExtentEditSession(TextService* service, ITfContext* context, RECT* out, BOOL* ok);
    ~GetTextExtentEditSession();
    STDMETHODIMP QueryInterface(REFIID riid, void** ppvObj) override;
    STDMETHODIMP_(ULONG) AddRef() override;
    STDMETHODIMP_(ULONG) Release() override;
    STDMETHODIMP DoEditSession(TfEditCookie ec) override;

private:
    LONG ref_ = 1;
    TextService* service_;
    ITfContext* context_;
    RECT* out_;
    BOOL* ok_;
};
