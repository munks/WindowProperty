#include <windows.h>
#include <shobjidl.h>
#include <wrl.h>

#include "Clipboard.hpp"
#include "CopyPath.hpp"

using namespace Microsoft::WRL;

namespace {
    LONG moduleReferences = 0;

    class ModuleReference {
    public:
        ModuleReference() { InterlockedIncrement(&moduleReferences); }
        ~ModuleReference() { InterlockedDecrement(&moduleReferences); }
    };

    class CopyPathCommand final :
        public RuntimeClass<RuntimeClassFlags<ClassicCom>, IExecuteCommand, IObjectWithSelection> {
    public:
        IFACEMETHODIMP SetKeyState(DWORD) override { return S_OK; }
        IFACEMETHODIMP SetParameters(LPCWSTR) override { return S_OK; }
        IFACEMETHODIMP SetPosition(POINT) override { return S_OK; }
        IFACEMETHODIMP SetShowWindow(int) override { return S_OK; }
        IFACEMETHODIMP SetNoShowUI(BOOL) override { return S_OK; }
        IFACEMETHODIMP SetDirectory(LPCWSTR) override { return S_OK; }

        IFACEMETHODIMP SetSelection(IShellItemArray* selection) override {
            selection_ = selection;
            return S_OK;
        }

        IFACEMETHODIMP GetSelection(REFIID iid, void** selection) override {
            if (!selection) return E_POINTER;
            *selection = nullptr;
            return selection_ ? selection_.CopyTo(iid, selection) : E_FAIL;
        }

        IFACEMETHODIMP Execute() override {
            if (!selection_) return E_INVALIDARG;
            DWORD count = 0;
            HRESULT result = selection_->GetCount(&count);
            if (FAILED(result)) return result;
            if (count != 1) return E_INVALIDARG;

            ComPtr<IShellItem> item;
            result = selection_->GetItemAt(0, &item);
            if (FAILED(result)) return result;

            PWSTR path = nullptr;
            result = item->GetDisplayName(SIGDN_FILESYSPATH, &path);
            if (SUCCEEDED(result)) result = CopyPathToClipboard(path);
            CoTaskMemFree(path);
            return result;
        }

    private:
        ModuleReference moduleReference_;
        ComPtr<IShellItemArray> selection_;
    };

    class CopyPathFactory final : public RuntimeClass<RuntimeClassFlags<ClassicCom>, IClassFactory> {
    public:
        IFACEMETHODIMP CreateInstance(IUnknown* outer, REFIID iid, void** object) override {
            if (!object) return E_POINTER;
            *object = nullptr;
            if (outer) return CLASS_E_NOAGGREGATION;
            auto command = Make<CopyPathCommand>();
            return command ? command.CopyTo(iid, object) : E_OUTOFMEMORY;
        }

        IFACEMETHODIMP LockServer(BOOL lock) override {
            if (lock) InterlockedIncrement(&moduleReferences);
            else InterlockedDecrement(&moduleReferences);
            return S_OK;
        }

    private:
        ModuleReference moduleReference_;
    };
}

STDAPI DllGetClassObject(REFCLSID clsid, REFIID iid, void** object) {
    if (!object) return E_POINTER;
    *object = nullptr;
    if (clsid != CopyPathClsid) return CLASS_E_CLASSNOTAVAILABLE;
    auto factory = Make<CopyPathFactory>();
    return factory ? factory.CopyTo(iid, object) : E_OUTOFMEMORY;
}

STDAPI DllCanUnloadNow() {
    return InterlockedCompareExchange(&moduleReferences, 0, 0) == 0 ? S_OK : S_FALSE;
}
