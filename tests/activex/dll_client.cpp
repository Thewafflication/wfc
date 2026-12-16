// A COM client of the test DLL `Shop` (tests/fixtures/activex/shop), written
// against COM alone: the same program runs the DLL that Visual Basic 6 makes
// of the project and the one WFC makes, and prints what it sees (ADR-0015).
//
//   dll_client <Shop.dll>                everything, through the file itself
//   dll_client --manifest <manifest>     makes Shop.Cart without registration
//   dll_client --install <Shop.dll>      registers it for this user, makes
//   (or --uninstall)                     Shop.Cart by its ProgID; removes it
//   dll_client --thread <Shop.dll>       calls it from a second thread
//   dll_client --deep <Shop.dll>         endless recursion is an error
// (a Visual Basic 6 DLL ends the program in the last two)

#define NOMINMAX
#include <windows.h>
// The order matters: windows.h comes first.
#include <oleauto.h>
#include <olectl.h>

#include <cstdio>
#include <string>
#include <thread>
#include <vector>

namespace {

std::string narrow(const wchar_t* const text) {
    if (text == nullptr) {
        return {};
    }
    const int size =
        WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), size, nullptr,
                        nullptr);
    result.pop_back();
    return result;
}

std::string hex(const HRESULT code) {
    char text[16] = {};
    std::snprintf(text, sizeof(text), "%08lX",
                  static_cast<unsigned long>(code));
    return text;
}

void line(const std::string& text) {
    std::printf("%s\n", text.c_str());
    std::fflush(stdout);
}

// What a VARIANT holds: its type and its text.
std::string show(const VARIANT& value) {
    if ((value.vt & VT_ARRAY) != 0) {
        LONG low = 0;
        LONG high = -1;
        SafeArrayGetLBound(value.parray, 1, &low);
        SafeArrayGetUBound(value.parray, 1, &high);
        return "array of " + std::to_string(value.vt & VT_TYPEMASK) + " (" +
               std::to_string(low) + " to " + std::to_string(high) + ")";
    }
    if (value.vt == VT_DISPATCH || value.vt == VT_UNKNOWN) {
        return value.punkVal != nullptr ? "an object" : "Nothing";
    }
    if (value.vt == VT_EMPTY) {
        return "Empty";
    }
    VARIANT text;
    VariantInit(&text);
    if (FAILED(VariantChangeTypeEx(&text, &value, 0x0409, 0, VT_BSTR))) {
        return "type " + std::to_string(value.vt);
    }
    std::string result = std::to_string(value.vt) + ":" + narrow(text.bstrVal);
    VariantClear(&text);
    return result;
}

// ----- Arguments ---------------------------------------------------------

VARIANT of_text(const wchar_t* const text) {
    VARIANT value;
    value.vt = VT_BSTR;
    value.bstrVal = SysAllocString(text);
    return value;
}

VARIANT of_long(const long number) {
    VARIANT value;
    value.vt = VT_I4;
    value.lVal = number;
    return value;
}

VARIANT of_double(const double number) {
    VARIANT value;
    value.vt = VT_R8;
    value.dblVal = number;
    return value;
}

VARIANT of_object(IDispatch* const object) {
    VARIANT value;
    value.vt = VT_DISPATCH;
    value.pdispVal = object;
    if (object != nullptr) {
        object->AddRef();
    }
    return value;
}

VARIANT left_out() {
    VARIANT value;
    value.vt = VT_ERROR;
    value.scode = DISP_E_PARAMNOTFOUND;
    return value;
}

template <typename Type>
VARIANT reference(const VARTYPE type, Type* const place) {
    VARIANT value;
    value.vt = static_cast<VARTYPE>(VT_BYREF | type);
    value.byref = place;
    return value;
}

// ----- The DLL -----------------------------------------------------------

struct Component final {
    HMODULE module{};
    ITypeLib* library{};

    explicit Component(const std::wstring& file) {
        LoadTypeLibEx(file.c_str(), REGKIND_NONE, &library);
        module = LoadLibraryExW(file.c_str(), nullptr,
                                LOAD_WITH_ALTERED_SEARCH_PATH);
        if (module == nullptr || library == nullptr) {
            line("cannot load " + narrow(file.c_str()));
            std::exit(2);
        }
    }
    ~Component() {
        if (library != nullptr) {
            library->Release();
        }
    }
    Component(const Component&) = delete;
    Component& operator=(const Component&) = delete;

    template <typename Function>
    [[nodiscard]] Function function(const char* const name) const {
        return reinterpret_cast<Function>(
            reinterpret_cast<void*>(GetProcAddress(module, name)));
    }
    [[nodiscard]] HRESULT can_unload() const {
        return function<HRESULT(STDAPICALLTYPE*)()>("DllCanUnloadNow")();
    }
    // The type of the name; its id in `id`.
    [[nodiscard]] ITypeInfo* type(const wchar_t* const name, GUID& id) const {
        for (UINT i = 0; i < library->GetTypeInfoCount(); ++i) {
            BSTR found = nullptr;
            library->GetDocumentation(static_cast<INT>(i), &found, nullptr,
                                      nullptr, nullptr);
            const bool same = found != nullptr && _wcsicmp(found, name) == 0;
            SysFreeString(found);
            if (same) {
                ITypeInfo* info = nullptr;
                library->GetTypeInfo(i, &info);
                TYPEATTR* attributes = nullptr;
                info->GetTypeAttr(&attributes);
                id = attributes->guid;
                info->ReleaseTypeAttr(attributes);
                return info;
            }
        }
        id = GUID{};
        return nullptr;
    }
    [[nodiscard]] GUID id(const wchar_t* const name) const {
        GUID result{};
        if (ITypeInfo* const info = type(name, result)) {
            info->Release();
        }
        return result;
    }
    HRESULT factory(REFCLSID clsid, IClassFactory** const made) const {
        *made = nullptr;
        return function<LPFNGETCLASSOBJECT>("DllGetClassObject")(
            clsid, IID_IClassFactory, reinterpret_cast<void**>(made));
    }
};

// The error object of the last call through a vtable or of a creation.
std::string error_object() {
    IErrorInfo* info = nullptr;
    if (GetErrorInfo(0, &info) != S_OK || info == nullptr) {
        return "no error object";
    }
    BSTR source = nullptr;
    BSTR description = nullptr;
    DWORD context = 0;
    info->GetSource(&source);
    info->GetDescription(&description);
    info->GetHelpContext(&context);
    std::string text = narrow(source) + ": " + narrow(description) + " (help " +
                       std::to_string(context) + ")";
    SysFreeString(source);
    SysFreeString(description);
    info->Release();
    return text;
}

constexpr WORD kCall = DISPATCH_METHOD;
constexpr WORD kGet = DISPATCH_PROPERTYGET;
constexpr WORD kLet = DISPATCH_PROPERTYPUT;
constexpr WORD kSet = DISPATCH_PROPERTYPUTREF;

// Calls a member by name, prints what comes back, and hands the result on.
HRESULT invoke(IDispatch* const object, const char* const label,
               const DISPID id, const WORD kind, std::vector<VARIANT> arguments,
               VARIANT* const result = nullptr) {
    std::vector<VARIANT> reversed(arguments.rbegin(), arguments.rend());
    DISPID put = DISPID_PROPERTYPUT;
    DISPPARAMS parameters{reversed.data(), nullptr,
                          static_cast<UINT>(reversed.size()), 0};
    if ((kind & (kLet | kSet)) != 0) {
        parameters.cNamedArgs = 1;
        parameters.rgdispidNamedArgs = &put;
    }
    VARIANT value;
    VariantInit(&value);
    EXCEPINFO raised{};
    const HRESULT done = object->Invoke(id, IID_NULL, 0x0409, kind, &parameters,
                                        &value, &raised, nullptr);
    std::string text = std::string(label) + ": ";
    if (done == DISP_E_EXCEPTION) {
        if (raised.pfnDeferredFillIn != nullptr) {
            raised.pfnDeferredFillIn(&raised);
        }
        text += "raises " + hex(raised.scode) + " " +
                narrow(raised.bstrSource) + ": " +
                narrow(raised.bstrDescription) + " (" +
                narrow(raised.bstrHelpFile) + " " +
                std::to_string(raised.dwHelpContext) + ")";
        SysFreeString(raised.bstrSource);
        SysFreeString(raised.bstrDescription);
        SysFreeString(raised.bstrHelpFile);
    } else if (FAILED(done)) {
        text += "fails " + hex(done);
    } else {
        text += show(value);
    }
    line(text);
    for (auto& item : reversed) {
        VariantClear(&item);
    }
    if (result != nullptr) {
        *result = value;
    } else {
        VariantClear(&value);
    }
    return done;
}

HRESULT call(IDispatch* const object, const wchar_t* const name,
             const WORD kind, std::vector<VARIANT> arguments = {},
             VARIANT* const result = nullptr) {
    auto* spelled = const_cast<LPOLESTR>(name);
    DISPID id = 0;
    if (const HRESULT found =
            object->GetIDsOfNames(IID_NULL, &spelled, 1, 0x0409, &id);
        FAILED(found)) {
        line(narrow(name) + ": no such member, " + hex(found));
        for (auto& item : arguments) {
            VariantClear(&item);
        }
        return found;
    }
    return invoke(object, narrow(name).c_str(), id, kind, std::move(arguments),
                  result);
}

// ----- Objects of this program -------------------------------------------

// What both objects of the client are: an IDispatch that lives as long as the
// program and counts its references.
struct ClientObject : IDispatch {
    virtual ~ClientObject() = default;

    STDMETHODIMP QueryInterface(REFIID wanted, void** const result) override {
        if (wanted != IID_IUnknown && wanted != IID_IDispatch &&
            wanted != events) {
            *result = nullptr;
            return E_NOINTERFACE;
        }
        *result = this;
        AddRef();
        return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return ++references; }
    STDMETHODIMP_(ULONG) Release() override { return --references; }
    STDMETHODIMP GetTypeInfoCount(UINT* const count) override {
        *count = 0;
        return S_OK;
    }
    STDMETHODIMP GetTypeInfo(UINT, LCID, ITypeInfo**) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP GetIDsOfNames(REFIID, LPOLESTR* const names, UINT, LCID,
                               DISPID* const ids) override {
        ids[0] = _wcsicmp(names[0], L"Hear") == 0 ? 7 : DISPID_UNKNOWN;
        return ids[0] == 7 ? S_OK : DISP_E_UNKNOWNNAME;
    }

    GUID events{};
    ULONG references{1};
};

// Handles the events of a Cart; `cancel` goes back through the ByRef argument.
struct EventSink final : ClientObject {
    STDMETHODIMP Invoke(const DISPID id, REFIID, LCID, WORD,
                        DISPPARAMS* const given, VARIANT*, EXCEPINFO*,
                        UINT*) override {
        std::string text = "  event " + std::to_string(id);
        for (UINT i = given->cArgs; i-- > 0U;) {
            VARIANT& argument = given->rgvarg[i];
            if (argument.vt == (VT_BYREF | VT_BOOL)) {
                text += *argument.pboolVal != 0 ? " (True)" : " (False)";
                *argument.pboolVal = cancel ? VARIANT_TRUE : VARIANT_FALSE;
            } else {
                text += " " + show(argument);
            }
        }
        line(text);
        return S_OK;
    }

    bool cancel{};
};

// The object the DLL calls back.
struct Listener final : ClientObject {
    STDMETHODIMP Invoke(const DISPID id, REFIID, LCID, WORD,
                        DISPPARAMS* const given, VARIANT* const result,
                        EXCEPINFO* const raised, UINT*) override {
        if (id != 7 || given->cArgs != 1U) {
            return DISP_E_MEMBERNOTFOUND;
        }
        VARIANT heard;
        VariantInit(&heard);
        VariantCopyInd(&heard, given->rgvarg);
        line("  heard " + show(heard));
        const bool refuse = std::wstring(heard.bstrVal) == L"no";
        VariantClear(&heard);
        if (refuse) {
            *raised = EXCEPINFO{};
            raised->scode = static_cast<SCODE>(0x80040123L);
            raised->bstrSource = SysAllocString(L"Client");
            raised->bstrDescription = SysAllocString(L"not now");
            return DISP_E_EXCEPTION;
        }
        if (result != nullptr) {
            VariantInit(result);
            *result = of_text(L"yes");
        }
        return S_OK;
    }
};

// ----- The checks --------------------------------------------------------

void check_members(IDispatch* const cart) {
    line("--- members");
    call(cart, L"Add", kCall, {of_text(L"a")});
    call(cart, L"Add", kCall, {of_text(L"b"), of_double(2.5), of_long(3)});
    call(cart, L"Add", kCall, {of_text(L"c"), left_out(), of_long(2)});
    invoke(cart, "default", DISPID_VALUE, kGet, {});
    call(cart, L"Total", kLet, {of_double(12.5)});
    call(cart, L"Total", kGet);
    call(cart, L"Total", kLet, {of_text(L"not a number")});
    call(cart, L"Owner", kLet, {of_text(L"Me")});
    call(cart, L"Owner", kGet);
    call(cart, L"Count", kLet, {of_text(L"7")});
    call(cart, L"Count", kGet);
    call(cart, L"Extra", kLet, {of_long(5)});
    call(cart, L"Tag", kGet);
    call(cart, L"Extra", kSet, {of_object(cart)});
    call(cart, L"Tag", kGet);
    call(cart, L"Extra", kLet, {of_long(0)});
    call(cart, L"Cell", kGet, {of_long(5), of_text(L"x")});
    call(cart, L"Cell", kLet, {of_long(3), of_text(L"x"), of_long(5)});
    call(cart, L"Total", kGet);
    call(cart, L"Sum", kCall);
    call(cart, L"Sum", kCall, {of_long(1), of_double(2.5), of_text(L"3")});
    call(cart, L"Options", kCall);
    call(cart, L"Options", kCall,
         {of_long(1), left_out(), left_out(), of_text(L"z")});
    call(cart, L"Compare", kCall, {of_text(L"a"), of_text(L"A")});
    call(cart, L"Compare", kCall, {of_text(L"a"), of_text(L"A"), of_long(0)});
    call(cart, L"Names", kCall);
    call(cart, L"Where", kCall);
    call(cart, L"Add", kCall,
         {of_text(L"d"), of_double(1), of_long(1), of_long(1)});
    call(cart, L"Secret", kCall);
    call(cart, L"Priv", kCall);
    call(cart, L"IShape_Area", kCall, {of_double(1)});
}

void check_references(IDispatch* const cart) {
    line("--- ByRef");
    long n = 1;
    BSTR s = SysAllocString(L"q");
    VARIANT v = of_long(5);
    short i = 3;
    VARIANT_BOOL b = VARIANT_FALSE;
    DATE d = 10;
    CY c{};
    c.int64 = 15000;
    call(
        cart, L"Bump", kCall,
        {reference(VT_I4, &n), reference(VT_BSTR, &s),
         reference(VT_VARIANT, &v), reference(VT_I2, &i),
         reference(VT_BOOL, &b), reference(VT_DATE, &d), reference(VT_CY, &c)});
    line("  " + std::to_string(n) + " " + narrow(s) + " " + show(v) + " " +
         std::to_string(i) + " " + std::to_string(b) + " " +
         std::to_string(static_cast<long>(d)) + " " +
         std::to_string(static_cast<long>(c.int64)));
    SysFreeString(s);
    VariantClear(&v);
    SAFEARRAY* numbers = SafeArrayCreateVector(VT_I4, 0, 3);
    call(cart, L"Arr", kCall,
         {reference(static_cast<VARTYPE>(VT_ARRAY | VT_I4), &numbers)});
    long first = 0;
    LONG index = 0;
    SafeArrayGetElement(numbers, &index, &first);
    line("  " + std::to_string(first));
    SafeArrayDestroy(numbers);
}

void check_errors(IDispatch* const cart) {
    line("--- errors");
    call(cart, L"Fail", kCall, {of_long(1000)});
    call(cart, L"Fail", kCall, {of_long(9)});
    call(cart, L"Fail", kCall, {of_long(static_cast<long>(0x80040201L))});
    call(cart, L"Fail", kCall, {of_long(0)});
    call(cart, L"Fail", kCall, {of_long(70000)});
    call(cart, L"Div", kCall);
    call(cart, L"Quiet", kCall);
    call(cart, L"Same", kCall, {of_object(nullptr)});
}

void check_objects(IDispatch* const cart) {
    line("--- objects");
    VARIANT item;
    if (SUCCEEDED(call(cart, L"MakeItem", kCall, {of_text(L"same")}, &item))) {
        call(item.pdispVal, L"Name", kGet);
        call(cart, L"Same", kCall, {of_object(item.pdispVal)});
        call(cart, L"Friend1", kSet, {of_object(item.pdispVal)});
        VariantClear(&item);
        VARIANT again;
        call(cart, L"Friend1", kGet, {}, &again);
        call(again.pdispVal, L"Name", kGet);
        VariantClear(&again);
        call(cart, L"Friend1", kSet, {of_object(nullptr)});
        call(cart, L"Log", kCall);
    }
    VARIANT inner;
    if (SUCCEEDED(call(cart, L"Inner", kCall, {}, &inner))) {
        call(inner.pdispVal, L"Hello", kCall, {of_long(3)});
        call(inner.pdispVal, L"Value", kLet, {of_long(9)});
        call(inner.pdispVal, L"Value", kGet);
        call(inner.pdispVal, L"Secret", kCall);
        IProvideClassInfo* described = nullptr;
        line("  says what it is: " +
             hex(inner.pdispVal->QueryInterface(
                 IID_IProvideClassInfo, reinterpret_cast<void**>(&described))));
        if (described != nullptr) {
            described->Release();
        }
        VariantClear(&inner);
    }
    VARIANT list;
    if (SUCCEEDED(call(cart, L"List", kCall, {}, &list))) {
        call(list.pdispVal, L"Count", kCall);
        call(list.pdispVal, L"Item", kCall, {of_long(2)});
        VariantClear(&list);
    }
    VARIANT walk;
    if (SUCCEEDED(invoke(cart, "NewEnum", DISPID_NEWENUM, kGet, {}, &walk))) {
        IEnumVARIANT* items = nullptr;
        walk.punkVal->QueryInterface(IID_IEnumVARIANT,
                                     reinterpret_cast<void**>(&items));
        VARIANT one;
        VariantInit(&one);
        ULONG count = 0;
        while (items != nullptr && items->Next(1, &one, &count) == S_OK) {
            line("  " + show(one));
            VariantClear(&one);
        }
        if (items != nullptr) {
            items->Release();
        }
        VariantClear(&walk);
    }
    Listener listener;
    call(cart, L"Tell", kCall, {of_object(&listener), of_text(L"hello")});
    call(cart, L"Tell", kCall, {of_object(&listener), of_text(L"no")});
    line("  references " + std::to_string(listener.references));
}

void check_events(const Component& shop, IDispatch* const cart) {
    line("--- events");
    const GUID events = shop.id(L"__Cart");
    IConnectionPointContainer* container = nullptr;
    IConnectionPoint* point = nullptr;
    if (FAILED(cart->QueryInterface(IID_IConnectionPointContainer,
                                    reinterpret_cast<void**>(&container))) ||
        FAILED(container->FindConnectionPoint(events, &point))) {
        line("no events");
        return;
    }
    EventSink sink;
    sink.events = events;
    DWORD cookie = 0;
    line("advise " + hex(point->Advise(&sink, &cookie)));
    call(cart, L"Add", kCall, {of_text(L"e")});
    sink.cancel = true;
    call(cart, L"Add", kCall, {of_text(L"f")});
    line("unadvise " + hex(point->Unadvise(cookie)));
    line("again " + hex(point->Unadvise(cookie)));
    call(cart, L"Add", kCall, {of_text(L"g")});
    line("  references " + std::to_string(sink.references));
    IConnectionPoint* other = nullptr;
    line("another interface " +
         hex(container->FindConnectionPoint(IID_IDispatch, &other)));
    IProvideClassInfo* described = nullptr;
    ITypeInfo* info = nullptr;
    if (SUCCEEDED(cart->QueryInterface(IID_IProvideClassInfo,
                                       reinterpret_cast<void**>(&described))) &&
        SUCCEEDED(described->GetClassInfo(&info))) {
        BSTR name = nullptr;
        info->GetDocumentation(MEMBERID_NIL, &name, nullptr, nullptr, nullptr);
        line("class " + narrow(name));
        SysFreeString(name);
        info->Release();
        described->Release();
    }
    point->Release();
    container->Release();
}

// Calls a member through the vtable, at the place the type library gives.
void call_vtable(IUnknown* const object, ITypeInfo* const type,
                 const wchar_t* const name, const INVOKEKIND kind,
                 std::vector<VARIANT> arguments, const VARTYPE result) {
    HREFTYPE reference_type = 0;
    ITypeInfo* vtable = nullptr;
    if (FAILED(type->GetRefTypeOfImplType(static_cast<UINT>(-1),
                                          &reference_type)) ||
        FAILED(type->GetRefTypeInfo(reference_type, &vtable))) {
        line("no vtable");
        return;
    }
    auto* spelled = const_cast<LPOLESTR>(name);
    MEMBERID id = 0;
    vtable->GetIDsOfNames(&spelled, 1, &id);
    TYPEATTR* attributes = nullptr;
    vtable->GetTypeAttr(&attributes);
    for (UINT i = 0; i < attributes->cFuncs; ++i) {
        FUNCDESC* function = nullptr;
        vtable->GetFuncDesc(i, &function);
        if (function->memid == id && function->invkind == kind) {
            std::vector<VARTYPE> types;
            std::vector<VARIANTARG*> places;
            for (auto& argument : arguments) {
                // A Variant goes as it is, anything else as what it holds.
                const bool whole =
                    function->lprgelemdescParam[places.size()].tdesc.vt ==
                    VT_VARIANT;
                types.push_back(whole ? static_cast<VARTYPE>(VT_VARIANT)
                                      : argument.vt);
                places.push_back(&argument);
            }
            VARIANT value;
            VariantInit(&value);
            VARIANT into;
            if (result != VT_EMPTY) {
                into = reference(result, &value.llVal);
                value.vt = result;
                value.llVal = 0;
                types.push_back(into.vt);
                places.push_back(&into);
            }
            VARIANT code;
            VariantInit(&code);
            SetErrorInfo(0, nullptr);
            DispCallFunc(object, static_cast<ULONG_PTR>(function->oVft),
                         CC_STDCALL, VT_ERROR, static_cast<UINT>(places.size()),
                         types.data(), places.data(), &code);
            line(narrow(name) + " " + hex(code.scode) + " " +
                 (FAILED(code.scode) ? error_object() : show(value)));
            VariantClear(&value);
        }
        vtable->ReleaseFuncDesc(function);
    }
    vtable->ReleaseTypeAttr(attributes);
    vtable->Release();
    for (auto& argument : arguments) {
        VariantClear(&argument);
    }
}

void check_vtable(const Component& shop, IDispatch* const cart) {
    line("--- vtable");
    GUID id{};
    ITypeInfo* const type = shop.type(L"_Cart", id);
    IUnknown* early = nullptr;
    line("_Cart " +
         hex(cart->QueryInterface(id, reinterpret_cast<void**>(&early))));
    if (early == nullptr) {
        return;
    }
    VARIANT omitted = left_out();
    float half = 0.5F;
    VARIANT seven;
    seven.vt = VT_UI1;
    seven.bVal = 7;
    call_vtable(early, type, L"Count", INVOKE_PROPERTYPUT, {of_long(41)},
                VT_EMPTY);
    call_vtable(early, type, L"Count", INVOKE_PROPERTYGET, {}, VT_I4);
    call_vtable(
        early, type, L"Add", INVOKE_FUNC,
        {of_text(L"v"), of_double(2.5), reference(VT_VARIANT, &omitted)},
        VT_I4);
    call_vtable(early, type, L"Total", INVOKE_PROPERTYPUT, {of_double(3.25)},
                VT_EMPTY);
    call_vtable(early, type, L"Total", INVOKE_PROPERTYGET, {}, VT_R8);
    call_vtable(early, type, L"Owner", INVOKE_PROPERTYGET, {}, VT_BSTR);
    call_vtable(early, type, L"ByteFn", INVOKE_FUNC,
                {seven, reference(VT_R4, &half)}, VT_R4);
    call_vtable(early, type, L"Extra", INVOKE_PROPERTYPUT, {of_long(8)},
                VT_EMPTY);
    call_vtable(early, type, L"Div", INVOKE_FUNC, {}, VT_EMPTY);
    call_vtable(early, type, L"Fail", INVOKE_FUNC, {of_long(1000)}, VT_EMPTY);
    early->Release();
    type->Release();
    GUID shape_id{};
    ITypeInfo* const shape_type = shop.type(L"_IShape", shape_id);
    IDispatch* shape = nullptr;
    line("_IShape " +
         hex(cart->QueryInterface(shape_id, reinterpret_cast<void**>(&shape))));
    if (shape != nullptr) {
        call(shape, L"Area", kCall, {of_double(2)});
        call(shape, L"Sides", kGet);
        call(shape, L"Add", kCall, {of_text(L"z")});
        call_vtable(shape, shape_type, L"Area", INVOKE_FUNC, {of_double(4)},
                    VT_R8);
        IUnknown* one = nullptr;
        IUnknown* two = nullptr;
        shape->QueryInterface(IID_IUnknown, reinterpret_cast<void**>(&one));
        cart->QueryInterface(IID_IUnknown, reinterpret_cast<void**>(&two));
        line(one == two ? "one object" : "two objects");
        one->Release();
        two->Release();
        shape->Release();
    }
    shape_type->Release();
}

void check_windows(IDispatch* const cart) {
    line("--- windows");
    call(cart, L"Ask", kCall);
    call(cart, L"Loose", kCall);
}

int check_everything(const std::wstring& file) {
    Listener held;
    {
        const Component shop(file);
        line("--- classes");
        IClassFactory* factory = nullptr;
        line("idle " + hex(shop.can_unload()));
        line("unknown class " + hex(shop.factory(IID_IUnknown, &factory)));
        line("Item " + hex(shop.factory(shop.id(L"Item"), &factory)));
        line("Faulty " + hex(shop.factory(shop.id(L"Faulty"), &factory)));
        IDispatch* faulty = nullptr;
        if (factory != nullptr) {
            SetErrorInfo(0, nullptr);
            const HRESULT made = factory->CreateInstance(
                nullptr, IID_IDispatch, reinterpret_cast<void**>(&faulty));
            line("  create " + hex(made) + " " + error_object());
            factory->Release();
        }
        line("Cart " + hex(shop.factory(shop.id(L"Cart"), &factory)));
        if (factory == nullptr) {
            return 1;
        }
        IDispatch* cart = nullptr;
        line("  create " +
             hex(factory->CreateInstance(nullptr, IID_IDispatch,
                                         reinterpret_cast<void**>(&cart))));
        if (cart == nullptr) {
            return 1;
        }
        line("  in use " + hex(shop.can_unload()));
        call(cart, L"Log", kCall);
        check_members(cart);
        check_references(cart);
        check_errors(cart);
        check_objects(cart);
        check_events(shop, cart);
        check_vtable(shop, cart);
        check_windows(cart);
        line("--- the end");
        IDispatch* second = nullptr;
        factory->CreateInstance(nullptr, IID_IDispatch,
                                reinterpret_cast<void**>(&second));
        line("released, " + std::to_string(cart->Release()) + " left");
        call(second, L"Log", kCall);
        call(second, L"Hold", kCall, {of_object(&held)});
        line("held, references " + std::to_string(held.references));
        second->Release();
        factory->Release();
        line("idle " + hex(shop.can_unload()));
        FreeLibrary(shop.module);
        line(GetModuleHandleW(file.c_str()) != nullptr ? "still loaded"
                                                       : "unloaded");
        // A module-level variable held it until the DLL went away.
        line("let go, references " + std::to_string(held.references));
    }
    {
        // Loaded again it starts anew.
        const Component shop(file);
        IClassFactory* factory = nullptr;
        line("again " + hex(shop.factory(shop.id(L"Cart"), &factory)));
        IDispatch* cart = nullptr;
        if (factory != nullptr) {
            line("  create " +
                 hex(factory->CreateInstance(nullptr, IID_IDispatch,
                                             reinterpret_cast<void**>(&cart))));
            factory->Release();
        }
        if (cart != nullptr) {
            call(cart, L"Log", kCall);
            cart->Release();
        }
        FreeLibrary(shop.module);
    }
    line("done");
    return 0;
}

// Makes Shop.Cart as any program does: by its name.
int create_by_name() {
    CLSID clsid{};
    const HRESULT known = CLSIDFromProgID(L"Shop.Cart", &clsid);
    IDispatch* cart = nullptr;
    const HRESULT made =
        FAILED(known)
            ? known
            : CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER,
                               IID_IDispatch, reinterpret_cast<void**>(&cart));
    line("Shop.Cart " + hex(made));
    if (cart == nullptr) {
        return 1;
    }
    call(cart, L"Add", kCall, {of_text(L"a")});
    cart->Release();
    CoFreeUnusedLibrariesEx(0, 0);
    return 0;
}

int with_manifest(const std::wstring& manifest) {
    ACTCTXW request{};
    request.cbSize = sizeof(request);
    request.lpSource = manifest.c_str();
    const HANDLE context = CreateActCtxW(&request);
    ULONG_PTR cookie = 0;
    if (context == INVALID_HANDLE_VALUE ||
        ActivateActCtx(context, &cookie) == FALSE) {
        line("the manifest is refused, error " +
             std::to_string(GetLastError()));
        return 1;
    }
    const int result = create_by_name();
    DeactivateActCtx(0, cookie);
    ReleaseActCtx(context);
    return result;
}

int install(const std::wstring& file, const bool add) {
    const Component shop(file);
    const auto change =
        shop.function<HRESULT(STDAPICALLTYPE*)(BOOL, LPCWSTR)>("DllInstall");
    const HRESULT done = change(add ? TRUE : FALSE, L"user");
    line(std::string(add ? "install " : "uninstall ") + hex(done));
    FreeLibrary(shop.module);
    if (add) {
        return FAILED(done) ? 1 : create_by_name();
    }
    CLSID clsid{};
    line(FAILED(CLSIDFromProgID(L"Shop.Cart", &clsid)) ? "gone"
                                                       : "still registered");
    return FAILED(done) ? 1 : 0;
}

int endless_recursion(const std::wstring& file) {
    const Component shop(file);
    IClassFactory* factory = nullptr;
    shop.factory(shop.id(L"Cart"), &factory);
    IDispatch* cart = nullptr;
    if (factory == nullptr ||
        FAILED(factory->CreateInstance(nullptr, IID_IDispatch,
                                       reinterpret_cast<void**>(&cart)))) {
        return 1;
    }
    call(cart, L"Deep", kCall, {of_long(1)});
    call(cart, L"Nest", kCall, {of_long(50)});
    call(cart, L"Count", kGet);
    cart->Release();
    factory->Release();
    return 0;
}

// An object belongs to the thread that made the first one: a call from
// another thread that does not go through COM's marshalling is refused.
int from_another_thread(const std::wstring& file) {
    const Component shop(file);
    IClassFactory* factory = nullptr;
    shop.factory(shop.id(L"Cart"), &factory);
    IDispatch* cart = nullptr;
    if (factory == nullptr ||
        FAILED(factory->CreateInstance(nullptr, IID_IDispatch,
                                       reinterpret_cast<void**>(&cart)))) {
        return 1;
    }
    std::thread([&] {
        CoInitialize(nullptr);
        call(cart, L"Count", kGet);
        IDispatch* other = nullptr;
        line("create " +
             hex(factory->CreateInstance(nullptr, IID_IDispatch,
                                         reinterpret_cast<void**>(&other))));
        CoUninitialize();
    }).join();
    call(cart, L"Count", kGet);
    cart->Release();
    factory->Release();
    return 0;
}

}  // namespace

int wmain(const int argument_count, const wchar_t* const arguments[]) {
    if (argument_count < 2) {
        line(
            "usage: dll_client [--manifest|--install|--uninstall|--thread|"
            "--deep] <file>");
        return 2;
    }
    const std::wstring mode = argument_count > 2 ? arguments[1] : L"";
    const std::wstring file = arguments[argument_count - 1];
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const int result = mode == L"--manifest"    ? with_manifest(file)
                       : mode == L"--install"   ? install(file, true)
                       : mode == L"--uninstall" ? install(file, false)
                       : mode == L"--deep"      ? endless_recursion(file)
                       : mode == L"--thread"    ? from_another_thread(file)
                                                : check_everything(file);
    CoUninitialize();
    return result;
}
