#if defined(_WIN32) && !defined(__WINE__)

#include "server.hpp"

#include <array>
#include <map>
#include <mutex>
#include <new>
#include <utility>
#include <vector>

#include "objects.hpp"

namespace wfc::activex {

namespace {

using wfc::compiler::LibraryFailure;

[[nodiscard]] std::wstring file_of(const HMODULE module) {
    std::wstring buffer(32768, L'\0');
    const DWORD length = GetModuleFileNameW(module, buffer.data(),
                                            static_cast<DWORD>(buffer.size()));
    buffer.resize(length);
    return buffer;
}

// The DLLs this runtime serves.
struct Servers final {
    std::mutex guard;
    std::map<HMODULE, std::unique_ptr<Server>> by_module;
};

[[nodiscard]] Servers& servers() {
    static Servers all;
    return all;
}

[[nodiscard]] Server* find_server(const HMODULE module) {
    auto& all = servers();
    const std::lock_guard<std::mutex> lock(all.guard);
    const auto found = all.by_module.find(module);
    return found != all.by_module.end() ? found->second.get() : nullptr;
}

// Why the program of a DLL cannot run, for the one who asked for a class.
[[nodiscard]] HRESULT refuse(const std::string& problem) {
    LibraryFailure failure;
    failure.number = 429;
    failure.description = problem;
    failure.source = "WFC";
    return report(failure);
}

class Factory final : public IClassFactory {
public:
    Factory(Server& server, const ComClass& type)
        : server_(server), type_(type) {
        server_.use();
    }

    STDMETHODIMP QueryInterface(REFIID wanted, void** const result) override {
        if (result == nullptr) {
            return E_POINTER;
        }
        *result = nullptr;
        if (wanted != IID_IUnknown && wanted != IID_IClassFactory) {
            return E_NOINTERFACE;
        }
        *result = static_cast<IClassFactory*>(this);
        AddRef();
        return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return ++references_; }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG left = --references_;
        if (left == 0U) {
            delete this;
        }
        return left;
    }
    STDMETHODIMP CreateInstance(IUnknown* const outer, REFIID wanted,
                                void** const result) override {
        if (result == nullptr) {
            return E_POINTER;
        }
        *result = nullptr;
        if (outer != nullptr) {
            return CLASS_E_NOAGGREGATION;
        }
        if (!server_.on_its_thread()) {
            return RPC_E_WRONG_THREAD;
        }
        try {
            return create(wanted, result);
        } catch (const std::bad_alloc&) {
            return E_OUTOFMEMORY;
        } catch (...) {
            return E_UNEXPECTED;
        }
    }
    STDMETHODIMP LockServer(const BOOL lock) override {
        if (lock != FALSE) {
            server_.use();
        } else {
            server_.leave();
        }
        return S_OK;
    }

private:
    ~Factory() { server_.leave(); }

    [[nodiscard]] HRESULT create(REFIID wanted, void** const result) {
        LibraryFailure failure;
        auto& program = server_.program();
        SetErrorInfo(0, nullptr);
        if (!program.start(failure)) {
            return report(failure);
        }
        if (type_.is_control) {
            const ComPointer<IDispatch> made(
                server_.new_control(type_, failure));
            return made ? made->QueryInterface(wanted, result)
                        : report(failure);
        }
        auto* const object = program.create(type_.key, failure);
        if (object == nullptr) {
            return report(failure);
        }
        const ComPointer<IDispatch> made(server_.dispatch_of(object));
        program.release(object);
        return made->QueryInterface(wanted, result);
    }

    Server& server_;
    const ComClass& type_;
    ULONG references_{1};
};

// ----- Registration ------------------------------------------------------

class RegistryWriter final {
public:
    RegistryWriter(const HKEY root, std::wstring prefix)
        : root_(root), prefix_(std::move(prefix)) {}

    void set(const std::wstring& key, const std::wstring& value) {
        if (result_ != ERROR_SUCCESS) {
            return;
        }
        HKEY opened = nullptr;
        result_ = RegCreateKeyExW(root_, (prefix_ + key).c_str(), 0, nullptr, 0,
                                  KEY_WRITE, nullptr, &opened, nullptr);
        if (result_ != ERROR_SUCCESS) {
            return;
        }
        if (!value.empty()) {
            result_ = RegSetValueExW(
                opened, nullptr, 0, REG_SZ,
                reinterpret_cast<const BYTE*>(value.c_str()),
                static_cast<DWORD>((value.size() + 1U) * sizeof(wchar_t)));
        }
        RegCloseKey(opened);
    }
    void remove(const std::wstring& key) {
        const LSTATUS result = RegDeleteTreeW(root_, (prefix_ + key).c_str());
        if (result != ERROR_SUCCESS && result != ERROR_FILE_NOT_FOUND) {
            result_ = result;
        }
    }
    [[nodiscard]] HRESULT result() const {
        return HRESULT_FROM_WIN32(static_cast<DWORD>(result_));
    }

private:
    HKEY root_;
    std::wstring prefix_;
    LSTATUS result_{ERROR_SUCCESS};
};

// "Automation objects": what Visual Basic's components say they are.
constexpr const wchar_t* kAutomationObjects =
    L"{40FC6ED5-2438-11CF-A3DB-080036F12502}";

// "Controls".
constexpr const wchar_t* kControls = L"{40FC6ED4-2438-11CF-A3DB-080036F12502}";

// The functions for one user are of Windows Vista and later.
using RegisterForUser = HRESULT(STDAPICALLTYPE*)(ITypeLib*, OLECHAR*, OLECHAR*);
using UnregisterForUser = HRESULT(STDAPICALLTYPE*)(REFGUID, WORD, WORD, LCID,
                                                   SYSKIND);

template <typename Function>
[[nodiscard]] Function automation_function(const char* const name) {
    return reinterpret_cast<Function>(reinterpret_cast<void*>(
        GetProcAddress(GetModuleHandleW(L"oleaut32.dll"), name)));
}

[[nodiscard]] HRESULT register_types(ITypeLib* const library, std::wstring file,
                                     const bool add, const bool for_user) {
    if (add) {
        if (!for_user) {
            return RegisterTypeLib(library, file.data(), nullptr);
        }
        const auto function =
            automation_function<RegisterForUser>("RegisterTypeLibForUser");
        return function != nullptr ? function(library, file.data(), nullptr)
                                   : E_NOTIMPL;
    }
    TLIBATTR* attributes = nullptr;
    if (const HRESULT result = library->GetLibAttr(&attributes);
        FAILED(result)) {
        return result;
    }
    const TLIBATTR copy = *attributes;
    library->ReleaseTLibAttr(attributes);
    if (!for_user) {
        return UnRegisterTypeLib(copy.guid, copy.wMajorVerNum,
                                 copy.wMinorVerNum, copy.lcid, copy.syskind);
    }
    const auto function =
        automation_function<UnregisterForUser>("UnRegisterTypeLibForUser");
    return function != nullptr
               ? function(copy.guid, copy.wMajorVerNum, copy.wMinorVerNum,
                          copy.lcid, copy.syskind)
               : E_NOTIMPL;
}

[[nodiscard]] HRESULT change_registry(const HMODULE module, const bool add,
                                      const bool for_user) {
    const auto file = file_of(module);
    ComPointer<ITypeLib> library;
    if (const HRESULT result =
            LoadTypeLibEx(file.c_str(), REGKIND_NONE, library.put());
        FAILED(result)) {
        return result;
    }
    GUID library_id{};
    TLIBATTR* attributes = nullptr;
    if (SUCCEEDED(library->GetLibAttr(&attributes))) {
        library_id = attributes->guid;
        library->ReleaseTLibAttr(attributes);
    }
    BSTR library_name = nullptr;
    library->GetDocumentation(MEMBERID_NIL, &library_name, nullptr, nullptr,
                              nullptr);
    const std::wstring project = library_name != nullptr ? library_name : L"";
    SysFreeString(library_name);
    RegistryWriter registry(for_user ? HKEY_CURRENT_USER : HKEY_CLASSES_ROOT,
                            for_user ? L"Software\\Classes\\" : L"");
    for (UINT i = 0; i < library->GetTypeInfoCount(); ++i) {
        ComPointer<ITypeInfo> info;
        if (FAILED(library->GetTypeInfo(i, info.put()))) {
            continue;
        }
        const TypeAttributes type(info.get());
        if (type->typekind != TKIND_COCLASS ||
            (type->wTypeFlags & (TYPEFLAG_FCANCREATE | TYPEFLAG_FCONTROL)) ==
                0) {
            continue;
        }
        const bool is_control = (type->wTypeFlags & TYPEFLAG_FCONTROL) != 0;
        const std::wstring progid = project + L"." + widen(name_of(info.get()));
        const std::wstring id = guid_text(type->guid);
        const std::wstring key = L"CLSID\\" + id;
        if (!add) {
            registry.remove(key);
            registry.remove(progid);
            continue;
        }
        registry.set(key, progid);
        registry.set(key + L"\\Implemented Categories\\" + kAutomationObjects,
                     {});
        // No ThreadingModel: COM makes the objects in the first apartment of
        // the process, where the program lives.
        registry.set(key + L"\\InprocServer32", file);
        registry.set(key + L"\\ProgID", progid);
        registry.set(key + L"\\Programmable", {});
        registry.set(key + L"\\TypeLib", guid_text(library_id));
        registry.set(key + L"\\VERSION", L"1.0");
        if (is_control) {
            // What the lists of controls and the containers look for.
            registry.set(key + L"\\Implemented Categories\\" + kControls, {});
            registry.set(key + L"\\Control", {});
            registry.set(key + L"\\MiscStatus", L"0");
            registry.set(key + L"\\MiscStatus\\1", L"131473");
        }
        registry.set(progid, progid);
        registry.set(progid + L"\\Clsid", id);
    }
    if (FAILED(registry.result())) {
        return registry.result();
    }
    const HRESULT types = register_types(library.get(), file, add, for_user);
    // What is not registered needs no removal.
    return !add && types == TYPE_E_REGISTRYACCESS ? S_OK : types;
}

}  // namespace

HRESULT get_class_object(const HMODULE module, const LoadProgram load,
                         REFCLSID clsid, REFIID iid,
                         void** const result) noexcept {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = nullptr;
    try {
        auto* server = find_server(module);
        if (server == nullptr) {
            const auto file = file_of(module);
            auto library = ComLibrary::read(file, vtable_head(), &run_member);
            if (library == nullptr || library->by_clsid(clsid) == nullptr) {
                return CLASS_E_CLASSNOTAVAILABLE;
            }
            std::string problem;
            auto program = load(file, problem);
            if (program == nullptr) {
                return refuse(problem);
            }
            auto& all = servers();
            const std::lock_guard<std::mutex> lock(all.guard);
            auto& place = all.by_module[module];
            if (place == nullptr) {
                place = std::make_unique<Server>(std::move(program),
                                                 std::move(library));
            }
            server = place.get();
        }
        const auto* const type = server->library().by_clsid(clsid);
        if (type == nullptr || !type->creatable) {
            return CLASS_E_CLASSNOTAVAILABLE;
        }
        auto* const factory = new Factory(*server, *type);
        const HRESULT found = factory->QueryInterface(iid, result);
        factory->Release();
        return found;
    } catch (const std::bad_alloc&) {
        return E_OUTOFMEMORY;
    } catch (...) {
        return E_UNEXPECTED;
    }
}

HRESULT can_unload_now(const HMODULE module) noexcept {
    try {
        const auto* const server = find_server(module);
        return server == nullptr || !server->in_use() ? S_OK : S_FALSE;
    } catch (...) {
        return S_FALSE;
    }
}

HRESULT register_server(const HMODULE module, const bool add,
                        const bool for_user) noexcept {
    try {
        return change_registry(module, add, for_user);
    } catch (const std::bad_alloc&) {
        return E_OUTOFMEMORY;
    } catch (...) {
        return E_UNEXPECTED;
    }
}

void unload(const HMODULE module) noexcept {
    try {
        std::unique_ptr<Server> server;
        {
            auto& all = servers();
            const std::lock_guard<std::mutex> lock(all.guard);
            const auto found = all.by_module.find(module);
            if (found == all.by_module.end()) {
                return;
            }
            server = std::move(found->second);
            all.by_module.erase(found);
        }
        if (!server->on_its_thread()) {
            // Its windows and objects belong to another thread: they stay.
            static_cast<void>(server.release());
        }
    } catch (...) {
        // The process goes on without the DLL either way.
        return;
    }
}

}  // namespace wfc::activex

#endif
