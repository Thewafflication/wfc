// A container for the test controls `Gadgets` (tests/fixtures/activex/control),
// written against COM alone: the same program runs the .ocx that Visual Basic
// 6 makes of the project and the one WFC makes, and prints what it sees
// (ADR-0015).
//
//   ocx_client <Gadgets.ocx> [manifest]
//
// The manifest gives the control its type library without registration
// (Visual Basic 6 needs it). The control writes its own events to the file
// named by WFC_OCX_LOG; they are printed after each step, with a `>`.

#define NOMINMAX
#include <windows.h>
// The order matters: windows.h comes first.
#include <ocidl.h>
#include <oleauto.h>
#include <olectl.h>

#include <cstdio>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace {

std::string narrow(const wchar_t* const text) {
    if (text == nullptr || *text == L'\0') {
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

std::string hex(const unsigned long code) {
    char text[16] = {};
    std::snprintf(text, sizeof(text), "%08lX", code);
    return text;
}

std::string code(const HRESULT result) {
    return hex(static_cast<unsigned long>(result));
}

void line(const std::string& text) {
    std::printf("%s\n", text.c_str());
    std::fflush(stdout);
}

std::string show(const VARIANT& value) {
    VARIANT text;
    VariantInit(&text);
    if (value.vt == VT_EMPTY) {
        return "Empty";
    }
    if (FAILED(VariantChangeTypeEx(&text, &value, 0x0409, 0, VT_BSTR))) {
        return "type " + std::to_string(value.vt);
    }
    std::string result = std::to_string(value.vt) + ":" + narrow(text.bstrVal);
    VariantClear(&text);
    return result;
}

// ----- The control's own log ---------------------------------------------

std::wstring g_log;
std::size_t g_shown = 0;

void show_log() {
    std::ifstream stream(g_log.c_str());
    std::string text;
    std::size_t at = 0;
    while (std::getline(stream, text)) {
        if (at++ >= g_shown) {
            line("  > " + text);
            ++g_shown;
        }
    }
}

void step(const std::string& text) {
    line(text);
    show_log();
}

// ----- The container -----------------------------------------------------

// The objects live on the stack of main: they count nothing.
class Site final : public IOleClientSite,
                   public IOleInPlaceSite,
                   public IOleControlSite,
                   public IDispatch,
                   public IOleInPlaceFrame,
                   public IPropertyNotifySink,
                   public IAdviseSink {
public:
    HWND window{};
    RECT place{0, 0, 200, 100};
    IOleObject* control{};
    std::wstring name{L"Meter1"};
    bool quiet{};
    OLE_COLOR back{0x00C0C0C0};

    STDMETHODIMP QueryInterface(REFIID id, void** const result) override {
        *result = nullptr;
        if (id == IID_IUnknown || id == IID_IOleClientSite) {
            *result = static_cast<IOleClientSite*>(this);
        } else if (id == IID_IOleInPlaceSite || id == IID_IOleWindow) {
            *result = static_cast<IOleInPlaceSite*>(this);
        } else if (id == IID_IOleControlSite) {
            *result = static_cast<IOleControlSite*>(this);
        } else if (id == IID_IDispatch) {
            *result = static_cast<IDispatch*>(this);
        } else if (id == IID_IPropertyNotifySink) {
            *result = static_cast<IPropertyNotifySink*>(this);
        } else if (id == IID_IAdviseSink) {
            *result = static_cast<IAdviseSink*>(this);
        }
        return *result != nullptr ? S_OK : E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return 2; }
    STDMETHODIMP_(ULONG) Release() override { return 1; }

    // IOleClientSite
    STDMETHODIMP SaveObject() override { return S_OK; }
    STDMETHODIMP GetMoniker(DWORD, DWORD, IMoniker** const result) override {
        *result = nullptr;
        return E_NOTIMPL;
    }
    STDMETHODIMP GetContainer(IOleContainer** const result) override {
        *result = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP ShowObject() override { return S_OK; }
    STDMETHODIMP OnShowWindow(BOOL) override { return S_OK; }
    STDMETHODIMP RequestNewObjectLayout() override { return E_NOTIMPL; }

    // IOleInPlaceSite (and IOleWindow, IOleInPlaceFrame)
    STDMETHODIMP GetWindow(HWND* const result) override {
        *result = window;
        return S_OK;
    }
    STDMETHODIMP ContextSensitiveHelp(BOOL) override { return S_OK; }
    STDMETHODIMP CanInPlaceActivate() override { return S_OK; }
    STDMETHODIMP OnInPlaceActivate() override { return say("activate"); }
    STDMETHODIMP OnUIActivate() override { return say("UI activate"); }
    STDMETHODIMP GetWindowContext(IOleInPlaceFrame** const frame,
                                  IOleInPlaceUIWindow** const document,
                                  RECT* const position, RECT* const clip,
                                  OLEINPLACEFRAMEINFO* const info) override {
        *frame = this;
        *document = nullptr;
        *position = place;
        *clip = place;
        info->fMDIApp = FALSE;
        info->hwndFrame = window;
        info->haccel = nullptr;
        info->cAccelEntries = 0;
        return S_OK;
    }
    STDMETHODIMP Scroll(SIZE) override { return S_OK; }
    STDMETHODIMP OnUIDeactivate(BOOL) override { return say("UI deactivate"); }
    STDMETHODIMP OnInPlaceDeactivate() override { return say("deactivate"); }
    STDMETHODIMP DiscardUndoState() override { return S_OK; }
    STDMETHODIMP DeactivateAndUndo() override { return S_OK; }
    STDMETHODIMP OnPosRectChange(const RECT* const position) override {
        say("position " + std::to_string(position->right - position->left) +
            "x" + std::to_string(position->bottom - position->top));
        place = *position;
        IOleInPlaceObject* object = nullptr;
        if (control != nullptr &&
            SUCCEEDED(control->QueryInterface(
                IID_IOleInPlaceObject, reinterpret_cast<void**>(&object)))) {
            object->SetObjectRects(&place, &place);
            object->Release();
        }
        return S_OK;
    }
    STDMETHODIMP GetBorder(RECT*) override { return INPLACE_E_NOTOOLSPACE; }
    STDMETHODIMP RequestBorderSpace(LPCBORDERWIDTHS) override {
        return INPLACE_E_NOTOOLSPACE;
    }
    STDMETHODIMP SetBorderSpace(LPCBORDERWIDTHS) override { return S_OK; }
    STDMETHODIMP SetActiveObject(IOleInPlaceActiveObject* const object,
                                 LPCOLESTR) override {
        return say(object != nullptr ? "active object" : "no active object");
    }
    STDMETHODIMP InsertMenus(HMENU, LPOLEMENUGROUPWIDTHS) override {
        return S_OK;
    }
    STDMETHODIMP SetMenu(HMENU, HOLEMENU, HWND) override { return S_OK; }
    STDMETHODIMP RemoveMenus(HMENU) override { return S_OK; }
    STDMETHODIMP SetStatusText(LPCOLESTR) override { return S_OK; }
    STDMETHODIMP EnableModeless(BOOL) override { return S_OK; }
    STDMETHODIMP TranslateAccelerator(LPMSG, WORD) override { return S_FALSE; }

    // IOleControlSite
    STDMETHODIMP OnControlInfoChanged() override {
        return say("control info changed");
    }
    STDMETHODIMP LockInPlaceActive(BOOL) override { return S_OK; }
    STDMETHODIMP GetExtendedControl(IDispatch** const result) override {
        *result = nullptr;
        return E_NOTIMPL;
    }
    STDMETHODIMP TransformCoords(POINTL*, POINTF*, DWORD) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP TranslateAccelerator(MSG*, DWORD) override { return S_FALSE; }
    STDMETHODIMP OnFocus(const BOOL got) override {
        return say(got != FALSE ? "focus" : "no focus");
    }
    STDMETHODIMP ShowPropertyFrame() override { return E_NOTIMPL; }

    // IDispatch: the ambient properties
    STDMETHODIMP GetTypeInfoCount(UINT* const count) override {
        *count = 0;
        return S_OK;
    }
    STDMETHODIMP GetTypeInfo(UINT, LCID, ITypeInfo**) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP GetIDsOfNames(REFIID, LPOLESTR*, UINT, LCID,
                               DISPID*) override {
        return DISP_E_UNKNOWNNAME;
    }
    STDMETHODIMP Invoke(const DISPID id, REFIID, LCID, WORD, DISPPARAMS*,
                        VARIANT* const result, EXCEPINFO*, UINT*) override {
        if (result == nullptr) {
            return DISP_E_MEMBERNOTFOUND;
        }
        VariantInit(result);
        switch (id) {
            case DISPID_AMBIENT_USERMODE:
                result->vt = VT_BOOL;
                result->boolVal = VARIANT_TRUE;
                return S_OK;
            case DISPID_AMBIENT_DISPLAYNAME:
                result->vt = VT_BSTR;
                result->bstrVal = SysAllocString(name.c_str());
                return S_OK;
            case DISPID_AMBIENT_BACKCOLOR:
                result->vt = VT_I4;
                result->lVal = static_cast<LONG>(back);
                return S_OK;
            default:
                return DISP_E_MEMBERNOTFOUND;
        }
    }

    // IPropertyNotifySink
    STDMETHODIMP OnChanged(const DISPID id) override {
        return say("property changed " + std::to_string(id));
    }
    STDMETHODIMP OnRequestEdit(const DISPID id) override {
        return say("request edit " + std::to_string(id));
    }

    // IAdviseSink
    STDMETHODIMP_(void) OnDataChange(FORMATETC*, STGMEDIUM*) override {}
    STDMETHODIMP_(void) OnViewChange(DWORD, LONG) override {}
    STDMETHODIMP_(void) OnRename(IMoniker*) override {}
    STDMETHODIMP_(void) OnSave() override {}
    STDMETHODIMP_(void) OnClose() override { static_cast<void>(say("closed")); }

private:
    HRESULT say(const std::string& text) {
        if (!quiet) {
            show_log();
            line("  site: " + text);
        }
        return S_OK;
    }
};

// What the control raises.
class Events final : public IDispatch {
public:
    std::map<DISPID, std::string> names;
    int count{};

    STDMETHODIMP QueryInterface(REFIID id, void** const result) override {
        *result = id == IID_IUnknown || id == IID_IDispatch || id == wanted
                      ? static_cast<IDispatch*>(this)
                      : nullptr;
        return *result != nullptr ? S_OK : E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return 2; }
    STDMETHODIMP_(ULONG) Release() override { return 1; }
    STDMETHODIMP GetTypeInfoCount(UINT* const number) override {
        *number = 0;
        return S_OK;
    }
    STDMETHODIMP GetTypeInfo(UINT, LCID, ITypeInfo**) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP GetIDsOfNames(REFIID, LPOLESTR*, UINT, LCID,
                               DISPID*) override {
        return DISP_E_UNKNOWNNAME;
    }
    STDMETHODIMP Invoke(const DISPID id, REFIID, LCID, WORD,
                        DISPPARAMS* const given, VARIANT*, EXCEPINFO*,
                        UINT*) override {
        std::string text = "  event: " + names[id];
        for (UINT i = given->cArgs; i-- > 0U;) {
            text += " " + show(given->rgvarg[i]);
        }
        line(text);
        ++count;
        return S_OK;
    }
    IID wanted{};
};

class Bag final : public IPropertyBag {
public:
    std::map<std::wstring, VARIANT> values;

    ~Bag() {
        for (auto& item : values) {
            VariantClear(&item.second);
        }
    }
    STDMETHODIMP QueryInterface(REFIID id, void** const result) override {
        *result = id == IID_IUnknown || id == IID_IPropertyBag ? this : nullptr;
        return *result != nullptr ? S_OK : E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return 2; }
    STDMETHODIMP_(ULONG) Release() override { return 1; }
    STDMETHODIMP Read(LPCOLESTR const name, VARIANT* const value,
                      IErrorLog*) override {
        const auto found = values.find(name);
        if (found == values.end()) {
            return E_INVALIDARG;
        }
        const VARTYPE type = value->vt;
        VariantInit(value);
        const HRESULT copied = VariantCopy(value, &found->second);
        return type == VT_EMPTY || FAILED(copied)
                   ? copied
                   : VariantChangeType(value, value, 0, type);
    }
    STDMETHODIMP Write(LPCOLESTR const name, VARIANT* const value) override {
        VARIANT& kept = values[name];
        VariantInit(&kept);
        return VariantCopy(&kept, value);
    }
};

// ----- The steps ---------------------------------------------------------

void pump(const DWORD milliseconds) {
    const ULONGLONG until = GetTickCount64() + milliseconds;
    while (GetTickCount64() < until) {
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        Sleep(1);
    }
}

template <typename T>
T* ask(IUnknown* const object, REFIID id) {
    T* result = nullptr;
    if (object == nullptr ||
        FAILED(object->QueryInterface(id, reinterpret_cast<void**>(&result)))) {
        return nullptr;
    }
    return result;
}

// Caps Lock of the keyboard must not change what a key types here. This is the
// key state of this thread only.
void ignore_caps_lock() {
    BYTE keys[256]{};
    if (GetKeyboardState(keys) != FALSE) {
        keys[VK_CAPITAL] = 0;
        SetKeyboardState(keys);
    }
}

// A key for the window that has the focus, as a container passes it: first to
// the active object.
void press(IUnknown* const object, const WPARAM key) {
    IOleInPlaceActiveObject* const active =
        ask<IOleInPlaceActiveObject>(object, IID_IOleInPlaceActiveObject);
    ignore_caps_lock();
    PostMessageW(GetFocus(), WM_KEYDOWN, key, 1);
    PostMessageW(GetFocus(), WM_KEYUP, key, static_cast<LPARAM>(0xC0000001));
    std::string taken;
    const ULONGLONG until = GetTickCount64() + 50;
    while (GetTickCount64() < until) {
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_KEYDOWN && message.wParam == key) {
                const HRESULT result = active->TranslateAccelerator(&message);
                taken = code(result);
                if (result == S_OK) {
                    continue;
                }
            }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        Sleep(1);
    }
    step("key " + std::to_string(key) + " " + taken);
    active->Release();
}

std::string extent_of(IOleObject* const object) {
    SIZEL size{};
    const HRESULT result = object->GetExtent(DVASPECT_CONTENT, &size);
    return FAILED(result)
               ? code(result)
               : std::to_string(size.cx) + "x" + std::to_string(size.cy);
}

struct Late final {
    IDispatch* target{};

    HRESULT run(const wchar_t* const name, const WORD flags,
                std::vector<VARIANT> arguments, VARIANT* const result) {
        LPOLESTR text = const_cast<LPOLESTR>(name);
        DISPID id = 0;
        if (const HRESULT found = target->GetIDsOfNames(
                IID_NULL, &text, 1, LOCALE_USER_DEFAULT, &id);
            FAILED(found)) {
            return found;
        }
        DISPID put = DISPID_PROPERTYPUT;
        DISPPARAMS given{arguments.data(), nullptr,
                         static_cast<UINT>(arguments.size()), 0};
        if ((flags & DISPATCH_PROPERTYPUT) != 0) {
            given.cNamedArgs = 1;
            given.rgdispidNamedArgs = &put;
        }
        EXCEPINFO problem{};
        const HRESULT done =
            target->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT, flags, &given,
                           result, &problem, nullptr);
        const HRESULT told = done == DISP_E_EXCEPTION && problem.scode != 0
                                 ? problem.scode
                                 : done;
        SysFreeString(problem.bstrDescription);
        SysFreeString(problem.bstrSource);
        SysFreeString(problem.bstrHelpFile);
        return told;
    }
    std::string get(const wchar_t* const name) {
        VARIANT result;
        VariantInit(&result);
        const HRESULT done =
            run(name, DISPATCH_PROPERTYGET | DISPATCH_METHOD, {}, &result);
        const std::string text = FAILED(done) ? code(done) : show(result);
        VariantClear(&result);
        return text;
    }
    std::string put(const wchar_t* const name, const long value) {
        VARIANT given;
        given.vt = VT_I4;
        given.lVal = value;
        return code(run(name, DISPATCH_PROPERTYPUT, {given}, nullptr));
    }
    std::string put(const wchar_t* const name, const wchar_t* const value) {
        VARIANT given;
        given.vt = VT_BSTR;
        given.bstrVal = SysAllocString(value);
        const std::string text =
            code(run(name, DISPATCH_PROPERTYPUT, {given}, nullptr));
        VariantClear(&given);
        return text;
    }
};

void show_library(ITypeLib* const library, CLSID& meter, Events& events) {
    for (UINT i = 0; i < library->GetTypeInfoCount(); ++i) {
        ITypeInfo* info = nullptr;
        library->GetTypeInfo(i, &info);
        TYPEATTR* type = nullptr;
        info->GetTypeAttr(&type);
        BSTR name = nullptr;
        info->GetDocumentation(MEMBERID_NIL, &name, nullptr, nullptr, nullptr);
        line("type " + narrow(name) + " kind " +
             std::to_string(type->typekind) + " flags " +
             hex(type->wTypeFlags));
        if (type->typekind == TKIND_COCLASS && std::wstring(name) == L"Meter") {
            meter = type->guid;
        }
        const bool sends = std::wstring(name) == L"__Meter";
        if (sends) {
            events.wanted = type->guid;
        }
        for (UINT f = 0; f < type->cFuncs; ++f) {
            FUNCDESC* function = nullptr;
            info->GetFuncDesc(f, &function);
            BSTR member = nullptr;
            info->GetDocumentation(function->memid, &member, nullptr, nullptr,
                                   nullptr);
            if (function->wFuncFlags == 0 ||
                (function->memid & 0x60000000) != 0x60000000 ||
                function->memid >= 0x60030000) {
                line("  " + narrow(member) + " " +
                     hex(static_cast<unsigned long>(function->memid)) +
                     " kind " + std::to_string(function->invkind) + " flags " +
                     hex(function->wFuncFlags));
            }
            if (sends) {
                events.names[function->memid] = narrow(member);
            }
            SysFreeString(member);
            info->ReleaseFuncDesc(function);
        }
        SysFreeString(name);
        info->ReleaseTypeAttr(type);
        info->Release();
    }
}

struct Named final {
    const char* name;
    IID id;
};

void show_interfaces(IUnknown* const object) {
    const Named all[] = {
        {"IDispatch", IID_IDispatch},
        {"IOleObject", IID_IOleObject},
        {"IOleControl", IID_IOleControl},
        {"IOleWindow", IID_IOleWindow},
        {"IOleInPlaceObject", IID_IOleInPlaceObject},
        {"IOleInPlaceObjectWindowless", IID_IOleInPlaceObjectWindowless},
        {"IOleInPlaceActiveObject", IID_IOleInPlaceActiveObject},
        {"IViewObject", IID_IViewObject},
        {"IViewObject2", IID_IViewObject2},
        {"IViewObjectEx", IID_IViewObjectEx},
        {"IPersist", IID_IPersist},
        {"IPersistStream", IID_IPersistStream},
        {"IPersistStreamInit", IID_IPersistStreamInit},
        {"IPersistStorage", IID_IPersistStorage},
        {"IPersistPropertyBag", IID_IPersistPropertyBag},
        {"IPersistMemory", IID_IPersistMemory},
        {"IDataObject", IID_IDataObject},
        {"IProvideClassInfo", IID_IProvideClassInfo},
        {"IProvideClassInfo2", IID_IProvideClassInfo2},
        {"IConnectionPointContainer", IID_IConnectionPointContainer},
        {"ISpecifyPropertyPages", IID_ISpecifyPropertyPages},
        {"IPerPropertyBrowsing", IID_IPerPropertyBrowsing},
        {"IQuickActivate", IID_IQuickActivate},
        {"IPointerInactive", IID_IPointerInactive},
        {"ISupportErrorInfo", IID_ISupportErrorInfo},
        {"IOleCache", IID_IOleCache},
    };
    for (const auto& item : all) {
        IUnknown* const found = ask<IUnknown>(object, item.id);
        line("  " + std::string(item.name) +
             (found != nullptr ? " yes" : " no"));
        if (found != nullptr) {
            found->Release();
        }
    }
}

// The colors the control draws into a bitmap of 200 x 100 pixels.
std::string drawn(IUnknown* const object) {
    IViewObject* const view = ask<IViewObject>(object, IID_IViewObject);
    if (view == nullptr) {
        return "no view";
    }
    HDC screen = GetDC(nullptr);
    HDC dc = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, 200, 100);
    HGDIOBJ old = SelectObject(dc, bitmap);
    const RECT all{0, 0, 200, 100};
    FillRect(dc, &all, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
    const RECTL bounds{0, 0, 200, 100};
    const HRESULT result =
        view->Draw(DVASPECT_CONTENT, -1, nullptr, nullptr, nullptr, dc, &bounds,
                   nullptr, nullptr, 0);
    const std::string text = code(result) + " " + hex(GetPixel(dc, 40, 40)) +
                             " " + hex(GetPixel(dc, 190, 90));
    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
    view->Release();
    return text;
}

// The colors of the window of the control, which prints itself.
std::string window_colors(HWND window, const POINT first = {40, 40},
                          const POINT second = {190, 90}) {
    HDC screen = GetDC(nullptr);
    HDC dc = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, 400, 300);
    HGDIOBJ old = SelectObject(dc, bitmap);
    PrintWindow(window, dc, 0);
    const std::string text = hex(GetPixel(dc, first.x, first.y)) + " " +
                             hex(GetPixel(dc, second.x, second.y));
    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
    return text;
}

class Control final {
public:
    Site site;
    IUnknown* object{};
    IOleObject* ole{};
    Late late;

    Control(IClassFactory* const factory, HWND parent,
            const std::wstring& name) {
        site.window = parent;
        site.name = name;
        const HRESULT made = factory->CreateInstance(
            nullptr, IID_IUnknown, reinterpret_cast<void**>(&object));
        step("create " + code(made));
        ole = ask<IOleObject>(object, IID_IOleObject);
        late.target = ask<IDispatch>(object, IID_IDispatch);
        site.control = ole;
    }
    void sited() {
        step("set site " + code(ole->SetClientSite(&site)) + " " +
             extent_of(ole));
    }
    void activate(const LONG verb) {
        const HRESULT done =
            ole->DoVerb(verb, nullptr, &site, 0, site.window, &site.place);
        step("verb " + std::to_string(verb) + " " + code(done));
    }
    HWND window() const {
        HWND result = nullptr;
        if (IOleWindow* const own = ask<IOleWindow>(object, IID_IOleWindow)) {
            own->GetWindow(&result);
            own->Release();
        }
        return result;
    }
    void gone() {
        step("close " + code(ole->Close(OLECLOSE_NOSAVE)));
        step("unset site " + code(ole->SetClientSite(nullptr)));
        ole->Release();
        late.target->Release();
        step("release " + std::to_string(object->Release()));
    }
};

BOOL CALLBACK first_button(HWND window, LPARAM result) {
    wchar_t text[32] = {};
    GetWindowTextW(window, text, 32);
    if (std::wstring(text) == L"Press") {
        *reinterpret_cast<HWND*>(result) = window;
        return FALSE;
    }
    return TRUE;
}

int run(const std::wstring& file) {
    ITypeLib* library = nullptr;
    LoadTypeLibEx(file.c_str(), REGKIND_NONE, &library);
    HMODULE module =
        LoadLibraryExW(file.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (module == nullptr || library == nullptr) {
        line("cannot load the control");
        return 1;
    }
    CLSID meter{};
    Events events;
    show_library(library, meter, events);
    const auto get =
        reinterpret_cast<HRESULT(STDAPICALLTYPE*)(REFCLSID, REFIID, void**)>(
            reinterpret_cast<void*>(
                GetProcAddress(module, "DllGetClassObject")));
    IClassFactory* factory = nullptr;
    const HRESULT found =
        get(meter, IID_IClassFactory, reinterpret_cast<void**>(&factory));
    line("class object " + code(found));
    if (factory == nullptr) {
        return 1;
    }
    HWND parent =
        CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"Static",
                        L"container", WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN,
                        40, 40, 500, 400, nullptr, nullptr, nullptr, nullptr);

    line("--- a new control");
    {
        Control one(factory, parent, L"Meter1");
        if (one.ole == nullptr) {
            return 1;
        }
        show_interfaces(one.object);
        DWORD status = 0;
        line("misc status " +
             code(one.ole->GetMiscStatus(DVASPECT_CONTENT, &status)) + " " +
             hex(status));
        one.sited();
        IPersistStreamInit* const stream =
            ask<IPersistStreamInit>(one.object, IID_IPersistStreamInit);
        step("init new " + code(stream->InitNew()) + " " + extent_of(one.ole));
        SIZEL size{5292, 2646};  // 200 x 100 pixels at 96 dpi
        step("set extent " + code(one.ole->SetExtent(DVASPECT_CONTENT, &size)) +
             " " + extent_of(one.ole));
        IConnectionPointContainer* const points =
            ask<IConnectionPointContainer>(one.object,
                                           IID_IConnectionPointContainer);
        IConnectionPoint* sends = nullptr;
        IConnectionPoint* notifies = nullptr;
        DWORD first = 0;
        DWORD second = 0;
        line("find events " +
             code(points->FindConnectionPoint(events.wanted, &sends)));
        line("find notify " + code(points->FindConnectionPoint(
                                  IID_IPropertyNotifySink, &notifies)));
        if (sends != nullptr) {
            line("advise events " + code(sends->Advise(&events, &first)));
        }
        if (notifies != nullptr) {
            line("advise notify " +
                 code(notifies->Advise(
                     static_cast<IPropertyNotifySink*>(&one.site), &second)));
        }
        IEnumConnectionPoints* each = nullptr;
        line("list of points " + code(points->EnumConnectionPoints(&each)));
        if (each != nullptr) {
            IConnectionPoint* point = nullptr;
            int number = 0;
            while (each->Next(1, &point, nullptr) == S_OK) {
                ++number;
                point->Release();
            }
            line("points " + std::to_string(number));
            each->Release();
        }
        step("drawn " + drawn(one.object));
        one.activate(OLEIVERB_INPLACEACTIVATE);
        pump(50);
        step("window " + std::string(one.window() != nullptr ? "yes" : "no"));
        RECT box{};
        GetClientRect(one.window(), &box);
        line("size " + std::to_string(box.right) + "x" +
             std::to_string(box.bottom) + ", child " +
             std::to_string(GetParent(one.window()) == parent ? 1 : 0));
        step("colors " + window_colors(one.window()));
        step("drawn " + drawn(one.object));

        step("Level " + one.late.get(L"Level"));
        step("Title " + one.late.get(L"Title"));
        step("Level = 12 " + one.late.put(L"Level", 12));
        step("Level = -1 " + one.late.put(L"Level", -1));
        const POINT mark{190, 20};
        step("label " + window_colors(one.window(), mark, mark));
        step("Title = hello " + one.late.put(L"Title", L"hello"));
        pump(50);
        step("label " + window_colors(one.window(), mark, mark));
        step("Shape = 1 " + one.late.put(L"Shape", 1));
        step("Describe " + one.late.get(L"Describe"));
        step("Scale " + one.late.get(L"ScaleWidth"));

        IOleControl* const control =
            ask<IOleControl>(one.object, IID_IOleControl);
        step("freeze " + code(control->FreezeEvents(TRUE)));
        step("Level = 13 " + one.late.put(L"Level", 13));
        step("thaw " + code(control->FreezeEvents(FALSE)));
        one.site.back = 0x000000FF;
        step("ambient back color " +
             code(control->OnAmbientPropertyChange(DISPID_AMBIENT_BACKCOLOR)));
        CONTROLINFO info{};
        info.cb = sizeof(info);
        line("control info " + code(control->GetControlInfo(&info)) + " " +
             std::to_string(info.cAccel) + " " + std::to_string(info.dwFlags));
        control->Release();

        IOleInPlaceObject* const in_place =
            ask<IOleInPlaceObject>(one.object, IID_IOleInPlaceObject);
        one.site.place = RECT{10, 10, 310, 160};
        step("set rects " +
             code(in_place->SetObjectRects(&one.site.place, &one.site.place)) +
             " " + extent_of(one.ole));
        size = SIZEL{5292, 2646};
        step("set extent " + code(one.ole->SetExtent(DVASPECT_CONTENT, &size)) +
             " " + extent_of(one.ole));
        VARIANT arguments[2];
        arguments[0].vt = VT_R4;
        arguments[0].fltVal = 1800.0F;
        arguments[1].vt = VT_R4;
        arguments[1].fltVal = 3600.0F;
        step("Grow " +
             code(one.late.run(L"Grow", DISPATCH_METHOD,
                               {arguments[0], arguments[1]}, nullptr)) +
             " " + extent_of(one.ole));
        pump(50);
        step("label " + window_colors(one.window(), mark, mark));

        RECT part{0, 0, 30, 30};
        InvalidateRect(one.window(), &part, TRUE);
        pump(50);
        step("a part painted again");

        HWND button = nullptr;
        EnumChildWindows(one.window(), &first_button,
                         reinterpret_cast<LPARAM>(&button));
        line(button != nullptr ? "button" : "no button");
        PostMessageW(button, BM_CLICK, 0, 0);
        pump(80);
        step("clicked");
        // The innermost window there, as a real click has it.
        HWND under = one.window();
        for (HWND next = under; next != nullptr;) {
            under = next;
            next = ChildWindowFromPoint(under, POINT{20, 20});
            next = next == under ? nullptr : next;
        }
        PostMessageW(under, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(20, 20));
        PostMessageW(under, WM_LBUTTONUP, 0, MAKELPARAM(20, 20));
        pump(50);
        step("mouse");
        for (const WPARAM key : {WPARAM{VK_TAB}, WPARAM{'A'}, WPARAM{'B'},
                                 WPARAM{'X'}, WPARAM{VK_TAB}, WPARAM{VK_TAB}}) {
            press(one.object, key);
        }
        const int before = events.count;
        one.late.get(L"Start");
        for (int i = 0; i < 100 && events.count < before + 3; ++i) {
            pump(50);
        }
        step("beats");

        one.activate(OLEIVERB_UIACTIVATE);
        pump(50);
        step("focus inside " +
             std::to_string(IsChild(one.window(), GetFocus()) != FALSE ||
                            GetFocus() == one.window()));
        step("UI deactivate " + code(in_place->UIDeactivate()));
        SetFocus(parent);
        pump(50);
        step("focus away");
        one.activate(OLEIVERB_HIDE);
        one.activate(OLEIVERB_SHOW);
        pump(50);
        show_log();

        line("--- saved");
        Bag bag;
        IPersistPropertyBag* const saves =
            ask<IPersistPropertyBag>(one.object, IID_IPersistPropertyBag);
        if (stream != nullptr) {
            line("dirty " + code(stream->IsDirty()));
        }
        step("save " + code(saves->Save(&bag, TRUE, FALSE)));
        for (const auto& item : bag.values) {
            line("  " + narrow(item.first.c_str()) + " = " + show(item.second));
        }
        IStream* memory = nullptr;
        CreateStreamOnHGlobal(nullptr, TRUE, &memory);
        step("save to a stream " + code(stream->Save(memory, TRUE)));
        line("dirty " + code(stream->IsDirty()));

        line("--- loaded from a bag");
        {
            Control two(factory, parent, L"Meter2");
            two.site.quiet = true;
            two.sited();
            IPersistPropertyBag* const loads =
                ask<IPersistPropertyBag>(two.object, IID_IPersistPropertyBag);
            step("load " + code(loads->Load(&bag, nullptr)) + " " +
                 extent_of(two.ole));
            two.activate(OLEIVERB_INPLACEACTIVATE);
            step("Describe " + two.late.get(L"Describe"));
            loads->Release();
            two.gone();
        }
        line("--- loaded from a stream");
        {
            Control three(factory, parent, L"Meter3");
            three.site.quiet = true;
            three.sited();
            LARGE_INTEGER start{};
            memory->Seek(start, STREAM_SEEK_SET, nullptr);
            IPersistStreamInit* const loads =
                ask<IPersistStreamInit>(three.object, IID_IPersistStreamInit);
            step("load " + code(loads->Load(memory)) + " " +
                 extent_of(three.ole));
            three.activate(OLEIVERB_INPLACEACTIVATE);
            step("Describe " + three.late.get(L"Describe"));
            loads->Release();
            three.gone();
        }
        memory->Release();

        line("--- the end");
        step("in-place deactivate " + code(in_place->InPlaceDeactivate()));
        if (sends != nullptr) {
            sends->Unadvise(first);
            sends->Release();
        }
        if (notifies != nullptr) {
            notifies->Unadvise(second);
            notifies->Release();
        }
        points->Release();
        saves->Release();
        in_place->Release();
        stream->Release();
        one.gone();
    }

    line("--- through ATL");
    {
        HMODULE atl = LoadLibraryW(L"atl.dll");
        const auto init = reinterpret_cast<BOOL(WINAPI*)()>(
            reinterpret_cast<void*>(GetProcAddress(atl, "AtlAxWinInit")));
        const auto attach =
            reinterpret_cast<HRESULT(WINAPI*)(IUnknown*, HWND, IUnknown**)>(
                reinterpret_cast<void*>(
                    GetProcAddress(atl, "AtlAxAttachControl")));
        init();
        HWND frame =
            CreateWindowExW(0, L"AtlAxWin", L"", WS_CHILD | WS_VISIBLE, 0, 200,
                            200, 100, parent, nullptr, nullptr, nullptr);
        IUnknown* object = nullptr;
        factory->CreateInstance(nullptr, IID_IUnknown,
                                reinterpret_cast<void**>(&object));
        IUnknown* container = nullptr;
        line("attach " + code(attach(object, frame, &container)));
        pump(50);
        show_log();
        HWND child = GetWindow(frame, GW_CHILD);
        RECT box{};
        GetClientRect(child, &box);
        line("size " + std::to_string(box.right) + "x" +
             std::to_string(box.bottom) + " colors " + window_colors(child));
        if (container != nullptr) {
            container->Release();
        }
        object->Release();
        DestroyWindow(frame);
        pump(20);
        step("frame gone");
    }
    factory->Release();
    DestroyWindow(parent);
    const auto can_unload = reinterpret_cast<HRESULT(STDAPICALLTYPE*)()>(
        reinterpret_cast<void*>(GetProcAddress(module, "DllCanUnloadNow")));
    line("can unload " + code(can_unload()));
    library->Release();
    FreeLibrary(module);
    line("unloaded");
    return 0;
}

}  // namespace

int wmain(const int count, wchar_t* arguments[]) {
    if (count < 2) {
        line("usage: ocx_client <Gadgets.ocx> [manifest]");
        return 2;
    }
    // Its windows stay off the user's desktop.
    const std::wstring desktop_name =
        L"wfc-ocx-" + std::to_wstring(GetCurrentProcessId());
    HDESK desktop = CreateDesktopW(desktop_name.c_str(), nullptr, nullptr, 0,
                                   GENERIC_ALL, nullptr);
    if (desktop == nullptr || !SetThreadDesktop(desktop)) {
        line("no desktop");
        return 2;
    }
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    wchar_t folder[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, folder);
    g_log = std::wstring(folder) + L"wfc-ocx-" +
            std::to_wstring(GetCurrentProcessId()) + L".log";
    DeleteFileW(g_log.c_str());
    // (Also for a control that shares the C runtime of this program.)
    _wputenv_s(L"WFC_OCX_LOG", g_log.c_str());
    HANDLE context = INVALID_HANDLE_VALUE;
    ULONG_PTR cookie = 0;
    if (count > 2) {
        ACTCTXW request{};
        request.cbSize = sizeof(request);
        request.lpSource = arguments[2];
        context = CreateActCtxW(&request);
        if (context == INVALID_HANDLE_VALUE ||
            !ActivateActCtx(context, &cookie)) {
            line("the manifest cannot be used: " +
                 std::to_string(GetLastError()));
            return 2;
        }
    }
    OleInitialize(nullptr);
    const int result = run(arguments[1]);
    OleUninitialize();
    DeleteFileW(g_log.c_str());
    return result;
}
