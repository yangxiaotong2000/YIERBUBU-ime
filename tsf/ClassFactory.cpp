#include "Guid.h"
#include "TextService.h"

#include <new>

class ClassFactory : public IClassFactory {
public:
    ClassFactory() = default;

    STDMETHODIMP QueryInterface(REFIID riid, void** ppvObj) override {
        if (!ppvObj) return E_INVALIDARG;
        *ppvObj = nullptr;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IClassFactory)) {
            *ppvObj = static_cast<IClassFactory*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }

    STDMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&ref_); }
    STDMETHODIMP_(ULONG) Release() override {
        LONG v = InterlockedDecrement(&ref_);
        if (v == 0) delete this;
        return v;
    }

    STDMETHODIMP CreateInstance(IUnknown* outer, REFIID riid, void** ppvObj) override {
        if (ppvObj == nullptr) return E_INVALIDARG;
        *ppvObj = nullptr;
        if (outer != nullptr) return CLASS_E_NOAGGREGATION;
        TextService* service = new (std::nothrow) TextService();
        if (!service) return E_OUTOFMEMORY;
        HRESULT hr = service->QueryInterface(riid, ppvObj);
        service->Release();
        return hr;
    }

    STDMETHODIMP LockServer(BOOL lock) override {
        if (lock) InterlockedIncrement(&g_serverLocks);
        else InterlockedDecrement(&g_serverLocks);
        return S_OK;
    }

    static LONG g_serverLocks;

private:
    LONG ref_ = 1;
};

LONG ClassFactory::g_serverLocks = 0;
LONG g_dllRef = 0;

void DllAddRef() { InterlockedIncrement(&g_dllRef); }
void DllRelease() { InterlockedDecrement(&g_dllRef); }

STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, void** ppvObj) {
    if (!IsEqualCLSID(rclsid, CLSID_YierbubuTextService)) return CLASS_E_CLASSNOTAVAILABLE;
    ClassFactory* factory = new (std::nothrow) ClassFactory();
    if (!factory) return E_OUTOFMEMORY;
    HRESULT hr = factory->QueryInterface(riid, ppvObj);
    factory->Release();
    return hr;
}

STDAPI DllCanUnloadNow() {
    return (g_dllRef == 0 && ClassFactory::g_serverLocks == 0) ? S_OK : S_FALSE;
}
