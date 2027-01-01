#if defined(_WIN32) && !defined(__WINE__)

#define NOMINMAX
#include <windows.h>
// The order matters: windows.h comes first.
#include "control.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <new>
#include <utility>

#include "marshal.hpp"

namespace wfc::activex {

namespace {

using wfc::compiler::LibraryFailure;
using wfc::detail::AmbientProperties;
using wfc::detail::NativeEngine;
using wfc::detail::NativeError;
using wfc::detail::PropertyStore;
using wfc::detail::Value;

// What Visual Basic registers for its controls: they are inside-out, active
// when visible, and want their site before their properties.
constexpr DWORD kMiscStatus =
    OLEMISC_RECOMPOSEONRESIZE | OLEMISC_CANTLINKINSIDE | OLEMISC_INSIDEOUT |
    OLEMISC_ACTIVATEWHENVISIBLE | OLEMISC_SETCLIENTSITEFIRST;

template <typename Body>
[[nodiscard]] HRESULT guarded(Body&& body) noexcept {
    try {
        return body();
    } catch (const std::bad_alloc&) {
        return E_OUTOFMEMORY;
    } catch (...) {
        return E_UNEXPECTED;
    }
}

[[nodiscard]] SIZE dots_per_inch() {
    const HDC screen = GetDC(nullptr);
    const SIZE result{GetDeviceCaps(screen, LOGPIXELSX),
                      GetDeviceCaps(screen, LOGPIXELSY)};
    ReleaseDC(nullptr, screen);
    return result;
}

[[nodiscard]] SIZE pixels_of(const SIZEL size) {
    const SIZE dpi = dots_per_inch();
    return SIZE{MulDiv(size.cx, dpi.cx, 2540), MulDiv(size.cy, dpi.cy, 2540)};
}

[[nodiscard]] SIZEL extent_of(const SIZE pixels) {
    const SIZE dpi = dots_per_inch();
    return SIZEL{MulDiv(pixels.cx, 2540, dpi.cx),
                 MulDiv(pixels.cy, 2540, dpi.cy)};
}

[[nodiscard]] SIZE size_of(const RECT& place) {
    return SIZE{place.right - place.left, place.bottom - place.top};
}

// ----- Where the properties are ------------------------------------------

class BagStore final : public PropertyStore {
public:
    explicit BagStore(IPropertyBag& bag) : bag_(bag) {}

    bool read(const std::string& name, Value& value) override {
        VARIANT held;
        VariantInit(&held);
        if (FAILED(bag_.Read(widen(name).c_str(), &held, nullptr)) ||
            held.vt == VT_EMPTY) {
            return false;
        }
        bool omitted = false;
        value = read_value(ComType{}, &held, omitted);
        VariantClear(&held);
        return true;
    }
    bool write(const std::string& name, const Value& value) override {
        VARIANT held;
        VariantInit(&held);
        if (std::holds_alternative<wfc::detail::ObjectInstance>(value) ||
            FAILED(write_value(ComType{}, value, &held, false))) {
            return false;
        }
        const HRESULT result = bag_.Write(widen(name).c_str(), &held);
        VariantClear(&held);
        return SUCCEEDED(result);
    }

private:
    IPropertyBag& bag_;
};

// A stream holds the names and the values one after the other, behind "WFC1".
class StreamStore final : public PropertyStore {
public:
    StreamStore() = default;
    ~StreamStore() {
        for (auto& item : items_) {
            VariantClear(&item.value);
        }
    }

    bool read(const std::string& name, Value& value) override {
        const auto wanted = widen(name);
        for (const auto& item : items_) {
            if (CompareStringOrdinal(item.name.c_str(), -1, wanted.c_str(), -1,
                                     TRUE) == CSTR_EQUAL) {
                bool omitted = false;
                value = read_value(ComType{}, &item.value, omitted);
                return true;
            }
        }
        return false;
    }
    bool write(const std::string& name, const Value& value) override {
        Item item;
        item.name = widen(name);
        if (std::holds_alternative<wfc::detail::ObjectInstance>(value) ||
            FAILED(write_value(ComType{}, value, &item.value, false))) {
            return false;
        }
        if (item.value.vt != VT_BSTR && size_of_type(item.value.vt) == 0U) {
            VariantClear(&item.value);
            return false;  // an array
        }
        std::erase_if(items_, [&](Item& old) {
            const bool same =
                CompareStringOrdinal(old.name.c_str(), -1, item.name.c_str(),
                                     -1, TRUE) == CSTR_EQUAL;
            if (same) {
                VariantClear(&old.value);
            }
            return same;
        });
        items_.push_back(std::move(item));
        return true;
    }

    [[nodiscard]] HRESULT load(IStream& stream) {
        std::uint32_t mark = 0;
        std::uint32_t count = 0;
        if (!take(stream, mark) || mark != kMark || !take(stream, count)) {
            return E_FAIL;
        }
        for (std::uint32_t i = 0; i < count; ++i) {
            Item item;
            std::uint32_t length = 0;
            std::uint16_t type = 0;
            if (!take(stream, length) || length > kLongestName) {
                return E_FAIL;
            }
            item.name.resize(length);
            if (!take(stream, item.name.data(), length * sizeof(wchar_t)) ||
                !take(stream, type)) {
                return E_FAIL;
            }
            if (type == VT_BSTR) {
                if (!take_text(stream, item.value)) {
                    return E_FAIL;
                }
            } else {
                const std::size_t size = size_of_type(type);
                if (size == 0U ||
                    !take(stream, payload(type, item.value), size)) {
                    return E_FAIL;
                }
                item.value.vt = type;
            }
            items_.push_back(std::move(item));
        }
        return S_OK;
    }
    [[nodiscard]] HRESULT save(IStream& stream) {
        HRESULT result = S_OK;
        const auto put = [&](const void* const at, const std::size_t size) {
            if (SUCCEEDED(result) && size != 0U) {
                ULONG written = 0;
                result = stream.Write(at, static_cast<ULONG>(size), &written);
                if (SUCCEEDED(result) && written != size) {
                    result = STG_E_MEDIUMFULL;
                }
            }
        };
        const auto number = [&](const std::uint32_t value) {
            put(&value, sizeof(value));
        };
        number(kMark);
        number(static_cast<std::uint32_t>(items_.size()));
        for (auto& item : items_) {
            number(static_cast<std::uint32_t>(item.name.size()));
            put(item.name.data(), item.name.size() * sizeof(wchar_t));
            const std::uint16_t type = item.value.vt;
            put(&type, sizeof(type));
            if (type == VT_BSTR) {
                const UINT size = SysStringByteLen(item.value.bstrVal);
                number(size);
                put(item.value.bstrVal, size);
            } else {
                put(payload(type, item.value), size_of_type(type));
            }
        }
        return result;
    }

private:
    struct Item final {
        std::wstring name;
        VARIANT value{};
    };
    static constexpr std::uint32_t kMark = 0x31434657;  // "WFC1"
    static constexpr std::uint32_t kLongestName = 4096;

    // What a value takes in the stream; 0 for one that cannot be there.
    [[nodiscard]] static std::size_t size_of_type(const VARTYPE type) {
        switch (type) {
            case VT_EMPTY:
            case VT_NULL:
            case VT_UI1:
            case VT_I2:
            case VT_I4:
            case VT_I8:
            case VT_R4:
            case VT_R8:
            case VT_CY:
            case VT_DATE:
            case VT_BOOL:
            case VT_ERROR:
                return 8U;
            case VT_DECIMAL:
                return sizeof(DECIMAL);
            default:
                return 0U;
        }
    }
    [[nodiscard]] static void* payload(const VARTYPE type, VARIANT& value) {
        return type == VT_DECIMAL ? static_cast<void*>(&value.decVal)
                                  : static_cast<void*>(&value.llVal);
    }
    [[nodiscard]] static bool take(IStream& stream, void* const into,
                                   const std::size_t size) {
        ULONG got = 0;
        return size == 0U ||
               (SUCCEEDED(stream.Read(into, static_cast<ULONG>(size), &got)) &&
                got == size);
    }
    template <typename Number>
    [[nodiscard]] static bool take(IStream& stream, Number& into) {
        return take(stream, &into, sizeof(into));
    }
    // The length is the file's word: the text grows as it arrives.
    [[nodiscard]] static bool take_text(IStream& stream, VARIANT& into) {
        std::uint32_t left = 0;
        if (!take(stream, left)) {
            return false;
        }
        std::string bytes;
        while (left != 0U) {
            const std::size_t part = std::min<std::size_t>(left, 65536U);
            const std::size_t at = bytes.size();
            bytes.resize(at + part);
            if (!take(stream, bytes.data() + at, part)) {
                return false;
            }
            left -= static_cast<std::uint32_t>(part);
        }
        into.bstrVal = SysAllocStringByteLen(bytes.data(),
                                             static_cast<UINT>(bytes.size()));
        into.vt = VT_BSTR;
        return into.bstrVal != nullptr;
    }

    std::vector<Item> items_;
};

// The extent is a property of its own, as Visual Basic saves it.
constexpr const char* kExtentX = "_ExtentX";
constexpr const char* kExtentY = "_ExtentY";

[[nodiscard]] std::optional<LONG> length_in(PropertyStore& store,
                                            const char* const name) {
    Value value;
    if (!store.read(name, value)) {
        return std::nullopt;
    }
    VARIANT held;
    VariantInit(&held);
    std::optional<LONG> result;
    if (SUCCEEDED(write_value(ComType{}, value, &held, false)) &&
        SUCCEEDED(VariantChangeType(&held, &held, 0, VT_I4)) &&
        held.lVal >= 0) {
        result = held.lVal;
    }
    VariantClear(&held);
    return result;
}

}  // namespace

// ----- NotifyPoint -------------------------------------------------------

NotifyPoint::~NotifyPoint() {
    for (const auto& [cookie, sink] : sinks_) {
        sink->Release();
    }
}

void NotifyPoint::changed(const DISPID id) {
    std::vector<ComPointer<IPropertyNotifySink>> list;
    for (const auto& [cookie, sink] : sinks_) {
        sink->AddRef();
        list.emplace_back(sink);
    }
    for (const auto& sink : list) {
        static_cast<void>(sink->OnChanged(id));
    }
}

STDMETHODIMP NotifyPoint::QueryInterface(REFIID wanted, void** const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = nullptr;
    if (wanted != IID_IUnknown && wanted != IID_IConnectionPoint) {
        return E_NOINTERFACE;
    }
    *result = static_cast<IConnectionPoint*>(this);
    AddRef();
    return S_OK;
}

STDMETHODIMP NotifyPoint::GetConnectionInterface(IID* const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = IID_IPropertyNotifySink;
    return S_OK;
}

STDMETHODIMP NotifyPoint::GetConnectionPointContainer(
    IConnectionPointContainer** const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = &container_;
    container_.AddRef();
    return S_OK;
}

STDMETHODIMP NotifyPoint::Advise(IUnknown* const sink, DWORD* const cookie) {
    if (sink == nullptr || cookie == nullptr) {
        return E_POINTER;
    }
    *cookie = 0;
    IPropertyNotifySink* handler = nullptr;
    if (FAILED(sink->QueryInterface(IID_IPropertyNotifySink,
                                    reinterpret_cast<void**>(&handler)))) {
        return CONNECT_E_CANNOTCONNECT;
    }
    return guarded([&]() -> HRESULT {
        sinks_.emplace(next_, handler);
        *cookie = next_++;
        return S_OK;
    });
}

STDMETHODIMP NotifyPoint::Unadvise(const DWORD cookie) {
    const auto found = sinks_.find(cookie);
    if (found == sinks_.end()) {
        return CONNECT_E_NOCONNECTION;
    }
    IPropertyNotifySink* const sink = found->second;
    sinks_.erase(found);
    sink->Release();
    return S_OK;
}

STDMETHODIMP NotifyPoint::EnumConnections(IEnumConnections** const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = nullptr;
    return E_NOTIMPL;
}

// ----- ControlPart -------------------------------------------------------

ControlPart::ControlPart(Server& server, const ComClass& type,
                         std::shared_ptr<wfc::detail::InstanceData> control,
                         IConnectionPointContainer& object)
    : server_(server),
      type_(type),
      control_(std::move(control)),
      object_(object),
      notifies_(object) {
    static_cast<void>(run([&](NativeEngine& engine, NativeError&) {
        const auto [width, height] = engine.control_size(*control_);
        extent_ = SIZEL{std::lround(width * 2540.0 / 1440.0),
                        std::lround(height * 2540.0 / 1440.0)};
        return true;
    }));
}

ControlPart::~ControlPart() {
    static_cast<void>(run([&](NativeEngine& engine, NativeError&) {
        engine.release_control(*control_);
        return true;
    }));
}

void* ControlPart::find(REFIID wanted) {
    if (wanted == IID_IOleObject) {
        return static_cast<IOleObject*>(this);
    }
    if (wanted == IID_IOleControl) {
        return static_cast<IOleControl*>(this);
    }
    if (wanted == IID_IOleWindow || wanted == IID_IOleInPlaceObject) {
        return static_cast<IOleInPlaceObject*>(this);
    }
    if (wanted == IID_IOleInPlaceActiveObject) {
        return static_cast<IOleInPlaceActiveObject*>(this);
    }
    if (wanted == IID_IViewObject || wanted == IID_IViewObject2) {
        return static_cast<IViewObject2*>(this);
    }
    if (wanted == IID_IPersist || wanted == IID_IPersistStreamInit) {
        return static_cast<IPersistStreamInit*>(this);
    }
    if (wanted == IID_IPersistStorage) {
        return static_cast<IPersistStorage*>(this);
    }
    if (wanted == IID_IPersistPropertyBag) {
        return static_cast<IPersistPropertyBag*>(this);
    }
    return nullptr;
}

HRESULT ControlPart::run(const Work& work) {
    if (!server_.on_its_thread()) {
        return RPC_E_WRONG_THREAD;
    }
    return guarded([&]() -> HRESULT {
        LibraryFailure failure;
        return server_.program().with_engine(work, failure) ? S_OK
                                                            : report(failure);
    });
}

HWND ControlPart::window(const bool inner) {
    std::intptr_t handle = 0;
    static_cast<void>(run([&](NativeEngine& engine, NativeError&) {
        handle = engine.control_window(*control_, inner);
        return true;
    }));
    return reinterpret_cast<HWND>(handle);
}

// What the site says; the rest is as on a form.
AmbientProperties ControlPart::ambient() {
    AmbientProperties result;
    ComPointer<IDispatch> source;
    if (!site_ || FAILED(site_->QueryInterface(
                      IID_IDispatch, reinterpret_cast<void**>(source.put())))) {
        return result;
    }
    const auto ask = [&](const DISPID id, const VARTYPE type, VARIANT& value) {
        DISPPARAMS none{};
        VariantInit(&value);
        const bool good =
            SUCCEEDED(source->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT,
                                     DISPATCH_PROPERTYGET, &none, &value,
                                     nullptr, nullptr)) &&
            value.vt != VT_EMPTY &&
            SUCCEEDED(VariantChangeType(&value, &value, 0, type));
        if (!good) {
            VariantClear(&value);
        }
        return good;
    };
    VARIANT value;
    if (ask(DISPID_AMBIENT_DISPLAYNAME, VT_BSTR, value)) {
        result.display_name = narrow(value.bstrVal);
        VariantClear(&value);
    }
    if (ask(DISPID_AMBIENT_USERMODE, VT_BOOL, value)) {
        result.user_mode = value.boolVal != VARIANT_FALSE;
    }
    if (ask(DISPID_AMBIENT_BACKCOLOR, VT_I4, value)) {
        result.back_color = value.lVal;
    }
    if (ask(DISPID_AMBIENT_FORECOLOR, VT_I4, value)) {
        result.fore_color = value.lVal;
    }
    return result;
}

HRESULT ControlPart::begun() {
    if (prepared_) {
        return S_OK;
    }
    prepared_ = true;
    return run([&](NativeEngine& engine, NativeError& error) {
        return engine.change_ambient(*control_, ambient(), std::nullopt, error);
    });
}

HRESULT ControlPart::begin(PropertyStore* const store) {
    if (started_) {
        return CO_E_ALREADYINITIALIZED;
    }
    started_ = true;
    if (const HRESULT told = begun(); FAILED(told)) {
        return told;
    }
    if (store != nullptr) {
        // It has its size before it reads the properties.
        const auto width = length_in(*store, kExtentX);
        const auto height = length_in(*store, kExtentY);
        if (width && height) {
            extent_ = SIZEL{*width, *height};
            if (const HRESULT sized = size_to(pixels_of(extent_));
                FAILED(sized)) {
                return sized;
            }
        }
    }
    return run([&](NativeEngine& engine, NativeError& error) {
        return engine.start_control(*control_, store, error);
    });
}

HRESULT ControlPart::size_to(const SIZE pixels) {
    const SIZE dpi = dots_per_inch();
    return run([&](NativeEngine& engine, NativeError& error) {
        return engine.size_control(
            *control_, static_cast<double>(pixels.cx) * 1440.0 / dpi.cx,
            static_cast<double>(pixels.cy) * 1440.0 / dpi.cy, error);
    });
}

// ----- What happens in the program ---------------------------------------

void ControlPart::property_changed(const std::string& name) {
    dirty_ = true;
    DISPID id = DISPID_UNKNOWN;
    for (const auto& member : type_.face->members) {
        if (member.name == lower(name)) {
            id = member.id;
            break;
        }
    }
    notifies_.changed(id);
    if (view_sink_) {
        const ComPointer<IAdviseSink> sink = view_sink_;
        sink->OnViewChange(DVASPECT_CONTENT, -1);
    }
}

void ControlPart::resized(const double width, const double height) {
    const SIZE dpi = dots_per_inch();
    const SIZE pixels{std::lround(width * dpi.cx / 1440.0),
                      std::lround(height * dpi.cy / 1440.0)};
    extent_ = extent_of(pixels);
    dirty_ = true;
    if (active_ && in_place_) {
        // The container gives the place, with SetObjectRects.
        const RECT wanted{place_.left, place_.top, place_.left + pixels.cx,
                          place_.top + pixels.cy};
        const ComPointer<IOleInPlaceSite> site = in_place_;
        static_cast<void>(site->OnPosRectChange(&wanted));
    }
}

void ControlPart::tell_focus(const bool inside) {
    ComPointer<IOleControlSite> site;
    if (site_ &&
        SUCCEEDED(site_->QueryInterface(
            IID_IOleControlSite, reinterpret_cast<void**>(site.put())))) {
        static_cast<void>(site->OnFocus(inside ? TRUE : FALSE));
    }
}

void ControlPart::focus_moved(const bool inside) {
    if (!active_) {
        return;
    }
    AddRef();  // the container may let go of the control
    if (!inside) {
        if (ui_active_) {
            tell_focus(false);
        }
    } else {
        tell_focus(true);
        if (!ui_active_ && in_place_) {
            ui_active_ = true;
            static_cast<void>(in_place_->OnUIActivate());
            if (frame_) {
                static_cast<void>(frame_->SetActiveObject(
                    static_cast<IOleInPlaceActiveObject*>(this), nullptr));
            }
        }
    }
    Release();
}

// ----- IOleObject --------------------------------------------------------

STDMETHODIMP ControlPart::SetClientSite(IOleClientSite* const site) {
    if (site == nullptr && active_) {
        static_cast<void>(InPlaceDeactivate());
    }
    if (site != nullptr) {
        site->AddRef();
    }
    site_ = ComPointer<IOleClientSite>(site);
    return S_OK;
}

STDMETHODIMP ControlPart::GetClientSite(IOleClientSite** const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = site_.get();
    if (site_) {
        site_->AddRef();
    }
    return S_OK;
}

STDMETHODIMP ControlPart::Close(const DWORD save_option) {
    AddRef();
    if (save_option != OLECLOSE_NOSAVE && dirty_ && site_) {
        static_cast<void>(site_->SaveObject());
    }
    const HRESULT result = InPlaceDeactivate();
    if (advises_) {
        static_cast<void>(advises_->SendOnClose());
    }
    Release();
    return result;
}

STDMETHODIMP ControlPart::GetMoniker(DWORD, DWORD, IMoniker** const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = nullptr;
    return E_NOTIMPL;
}

STDMETHODIMP ControlPart::GetClipboardData(DWORD, IDataObject** const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = nullptr;
    return E_NOTIMPL;
}

STDMETHODIMP ControlPart::DoVerb(const LONG verb, LPMSG /*message*/,
                                 IOleClientSite* /*site*/, LONG /*index*/,
                                 HWND /*parent*/, LPCRECT /*place*/) {
    switch (verb) {
        case OLEIVERB_PRIMARY:
        case OLEIVERB_SHOW:
        case OLEIVERB_INPLACEACTIVATE:
            return activate(false);
        case OLEIVERB_UIACTIVATE:
            return activate(true);
        case OLEIVERB_HIDE: {
            if (const HWND own = window(false); own != nullptr) {
                ShowWindow(own, SW_HIDE);
            }
            return run([&](NativeEngine& engine, NativeError& error) {
                return engine.show_control(*control_, false, error);
            });
        }
        case OLEIVERB_DISCARDUNDOSTATE:
            return S_OK;
        default:
            return verb > 0 ? OLEOBJ_S_INVALIDVERB : E_NOTIMPL;
    }
}

STDMETHODIMP ControlPart::EnumVerbs(IEnumOLEVERB** const result) {
    return result == nullptr ? E_POINTER : OleRegEnumVerbs(type_.clsid, result);
}

STDMETHODIMP ControlPart::GetUserClassID(CLSID* const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = type_.clsid;
    return S_OK;
}

STDMETHODIMP ControlPart::GetUserType(DWORD, LPOLESTR* const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    return guarded([&]() -> HRESULT {
        const auto name = widen(type_.name);
        const std::size_t size = (name.size() + 1U) * sizeof(wchar_t);
        *result = static_cast<LPOLESTR>(CoTaskMemAlloc(size));
        if (*result == nullptr) {
            return E_OUTOFMEMORY;
        }
        std::memcpy(*result, name.c_str(), size);
        return S_OK;
    });
}

STDMETHODIMP ControlPart::SetExtent(const DWORD aspect, SIZEL* const size) {
    if (size == nullptr) {
        return E_POINTER;
    }
    if (aspect != DVASPECT_CONTENT) {
        return DV_E_DVASPECT;
    }
    if (size->cx < 0 || size->cy < 0) {
        return E_INVALIDARG;
    }
    extent_ = *size;
    dirty_ = true;
    if (active_ && in_place_) {
        const SIZE pixels = pixels_of(extent_);
        const RECT wanted{place_.left, place_.top, place_.left + pixels.cx,
                          place_.top + pixels.cy};
        const ComPointer<IOleInPlaceSite> site = in_place_;
        static_cast<void>(site->OnPosRectChange(&wanted));
    }
    // Otherwise the control hears of it when it is drawn or activated.
    return S_OK;
}

STDMETHODIMP ControlPart::GetExtent(const DWORD aspect, SIZEL* const size) {
    if (size == nullptr) {
        return E_POINTER;
    }
    if (aspect != DVASPECT_CONTENT) {
        return DV_E_DVASPECT;
    }
    *size = extent_;
    return S_OK;
}

STDMETHODIMP ControlPart::Advise(IAdviseSink* const sink, DWORD* const cookie) {
    if (!advises_) {
        if (const HRESULT made = CreateOleAdviseHolder(advises_.put());
            FAILED(made)) {
            return made;
        }
    }
    return advises_->Advise(sink, cookie);
}

STDMETHODIMP ControlPart::Unadvise(const DWORD cookie) {
    return advises_ ? advises_->Unadvise(cookie) : OLE_E_NOCONNECTION;
}

STDMETHODIMP ControlPart::EnumAdvise(IEnumSTATDATA** const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = nullptr;
    return advises_ ? advises_->EnumAdvise(result) : S_OK;
}

STDMETHODIMP ControlPart::GetMiscStatus(const DWORD aspect,
                                        DWORD* const status) {
    if (status == nullptr) {
        return E_POINTER;
    }
    *status = aspect == DVASPECT_CONTENT ? kMiscStatus : 0U;
    return S_OK;
}

// ----- IOleControl -------------------------------------------------------

STDMETHODIMP ControlPart::GetControlInfo(CONTROLINFO* const info) {
    if (info == nullptr) {
        return E_POINTER;
    }
    info->hAccel = nullptr;
    info->cAccel = 0;
    info->dwFlags = 0;
    return S_OK;
}

STDMETHODIMP ControlPart::OnAmbientPropertyChange(const DISPID id) {
    if (!prepared_) {
        return S_OK;  // it reads them when it starts
    }
    std::string name;  // of several at once: none
    switch (id) {
        case DISPID_AMBIENT_BACKCOLOR:
            name = "BackColor";
            break;
        case DISPID_AMBIENT_DISPLAYNAME:
            name = "DisplayName";
            break;
        case DISPID_AMBIENT_FONT:
            name = "Font";
            break;
        case DISPID_AMBIENT_FORECOLOR:
            name = "ForeColor";
            break;
        case DISPID_AMBIENT_LOCALEID:
            name = "LocaleID";
            break;
        case DISPID_AMBIENT_SCALEUNITS:
            name = "ScaleUnits";
            break;
        case DISPID_AMBIENT_TEXTALIGN:
            name = "TextAlign";
            break;
        case DISPID_AMBIENT_USERMODE:
            name = "UserMode";
            break;
        case DISPID_AMBIENT_UIDEAD:
            name = "UIDead";
            break;
        case DISPID_AMBIENT_DISPLAYASDEFAULT:
            name = "DisplayAsDefault";
            break;
        default:
            break;
    }
    return run([&](NativeEngine& engine, NativeError& error) {
        return engine.change_ambient(*control_, ambient(), name, error);
    });
}

// ----- In place ----------------------------------------------------------

STDMETHODIMP ControlPart::GetWindow(HWND* const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = active_ ? window(false) : nullptr;
    return *result != nullptr ? S_OK : E_FAIL;
}

// The window at its place, cut off where the container says.
void ControlPart::place_window() {
    const HWND own = window(false);
    if (own == nullptr) {
        return;
    }
    const SIZE size = size_of(place_);
    SetWindowPos(own, nullptr, place_.left, place_.top, size.cx, size.cy,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    RECT shown{};
    IntersectRect(&shown, &place_, &clip_);
    if (EqualRect(&shown, &place_) != FALSE) {
        SetWindowRgn(own, nullptr, TRUE);
    } else {
        OffsetRect(&shown, -place_.left, -place_.top);
        SetWindowRgn(own, CreateRectRgnIndirect(&shown), TRUE);
    }
}

HRESULT ControlPart::activate(const bool with_focus) {
    if (const HRESULT ready = begun(); FAILED(ready)) {
        return ready;
    }
    const HWND own = window(false);
    if (!site_ || own == nullptr) {
        return E_FAIL;
    }
    AddRef();
    const HRESULT result = [&]() -> HRESULT {
        if (!active_) {
            ComPointer<IOleInPlaceSite> place;
            if (const HRESULT found = site_->QueryInterface(
                    IID_IOleInPlaceSite, reinterpret_cast<void**>(place.put()));
                FAILED(found)) {
                return found;
            }
            if (place->CanInPlaceActivate() != S_OK) {
                return E_FAIL;
            }
            if (const HRESULT told = place->OnInPlaceActivate(); FAILED(told)) {
                return told;
            }
            in_place_ = std::move(place);
            active_ = true;
            HWND parent = nullptr;
            OLEINPLACEFRAMEINFO about{};
            about.cb = sizeof(about);
            ComPointer<IOleInPlaceUIWindow> document;
            HRESULT good = in_place_->GetWindow(&parent);
            if (SUCCEEDED(good)) {
                good = in_place_->GetWindowContext(frame_.put(), document.put(),
                                                   &place_, &clip_, &about);
            }
            if (FAILED(good) || parent == nullptr) {
                static_cast<void>(InPlaceDeactivate());
                return FAILED(good) ? good : E_FAIL;
            }
            SetWindowLongPtrW(own, GWL_STYLE,
                              (GetWindowLongPtrW(own, GWL_STYLE) &
                               ~static_cast<LONG_PTR>(WS_POPUP)) |
                                  WS_CHILD | WS_CLIPSIBLINGS);
            SetParent(own, parent);
            place_window();
            if (const HRESULT sized = size_to(size_of(place_)); FAILED(sized)) {
                static_cast<void>(InPlaceDeactivate());
                return sized;
            }
        }
        if (!active_) {
            return S_OK;  // its Resize had the container take it away
        }
        ShowWindow(own, SW_SHOWNA);
        if (const HRESULT shown =
                run([&](NativeEngine& engine, NativeError& error) {
                    return engine.show_control(*control_, true, error);
                });
            FAILED(shown)) {
            return shown;
        }
        if (with_focus) {
            static_cast<void>(run([&](NativeEngine& engine, NativeError&) {
                engine.focus_control(*control_);
                return true;
            }));
            if (!ui_active_) {
                focus_moved(true);  // the focus was there, or cannot come
            }
        }
        return S_OK;
    }();
    Release();
    return result;
}

STDMETHODIMP ControlPart::UIDeactivate() {
    if (!ui_active_) {
        return S_OK;
    }
    AddRef();
    ui_active_ = false;
    if (frame_) {
        static_cast<void>(frame_->SetActiveObject(nullptr, nullptr));
    }
    if (in_place_) {
        static_cast<void>(in_place_->OnUIDeactivate(FALSE));
    }
    tell_focus(false);
    Release();
    return S_OK;
}

// Tab goes on inside the control; past its last stop it is the container's.
STDMETHODIMP ControlPart::TranslateAccelerator(const LPMSG message) {
    if (message == nullptr) {
        return E_POINTER;
    }
    if (message->message != WM_KEYDOWN || message->wParam != VK_TAB ||
        GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0) {
        return S_FALSE;
    }
    bool moved = false;
    if (const HRESULT done = run([&](NativeEngine& engine, NativeError&) {
            moved =
                engine.tab_in_control(*control_, GetKeyState(VK_SHIFT) >= 0);
            return true;
        });
        FAILED(done)) {
        return done;
    }
    return moved ? S_OK : S_FALSE;
}

STDMETHODIMP ControlPart::InPlaceDeactivate() {
    if (!active_) {
        return S_OK;
    }
    AddRef();
    static_cast<void>(UIDeactivate());
    active_ = false;
    HRESULT result = run([&](NativeEngine& engine, NativeError& error) {
        return engine.show_control(*control_, false, error);
    });
    if (const HWND own = window(false); own != nullptr) {
        // The window waits without a parent for the next activation.
        ShowWindow(own, SW_HIDE);
        SetWindowRgn(own, nullptr, FALSE);
        SetParent(own, nullptr);
        SetWindowLongPtrW(own, GWL_STYLE,
                          (GetWindowLongPtrW(own, GWL_STYLE) &
                           ~static_cast<LONG_PTR>(WS_CHILD)) |
                              WS_POPUP);
    }
    frame_.reset();
    const ComPointer<IOleInPlaceSite> site = std::move(in_place_);
    in_place_.reset();
    if (site) {
        static_cast<void>(site->OnInPlaceDeactivate());
    }
    if (SUCCEEDED(result)) {
        result = size_to(pixels_of(extent_));
    }
    Release();
    return result;
}

STDMETHODIMP ControlPart::SetObjectRects(const LPCRECT place,
                                         const LPCRECT clip) {
    if (place == nullptr) {
        return E_POINTER;
    }
    if (!active_) {
        return E_UNEXPECTED;
    }
    place_ = *place;
    clip_ = clip != nullptr ? *clip : *place;
    place_window();
    return size_to(size_of(place_));
}

// ----- IViewObject2 ------------------------------------------------------

STDMETHODIMP ControlPart::Draw(const DWORD aspect, LONG /*index*/,
                               void* /*reserved*/, DVTARGETDEVICE* /*device*/,
                               HDC /*information*/, const HDC target,
                               const LPCRECTL bounds,
                               LPCRECTL /*window_bounds*/,
                               BOOL(STDMETHODCALLTYPE* /*go_on*/)(ULONG_PTR),
                               ULONG_PTR /*argument*/) {
    if (aspect != DVASPECT_CONTENT) {
        return DV_E_DVASPECT;
    }
    if (bounds == nullptr || target == nullptr) {
        return E_INVALIDARG;
    }
    if (const HRESULT ready = begun(); FAILED(ready)) {
        return ready;
    }
    if (!active_) {
        if (const HRESULT sized = size_to(pixels_of(extent_)); FAILED(sized)) {
            return sized;
        }
    }
    // What the program still has to draw.
    if (const HRESULT drawn = server_.drain(); FAILED(drawn)) {
        return drawn;
    }
    if (const HRESULT painted =
            run([&](NativeEngine& engine, NativeError& error) {
                return engine.paint_control(*control_, error);
            });
        FAILED(painted)) {
        return painted;
    }
    const HWND own = window(true);
    RECT area{};
    if (own == nullptr || GetClientRect(own, &area) == FALSE ||
        area.right <= 0 || area.bottom <= 0) {
        return OLE_E_BLANK;
    }
    const HDC memory = CreateCompatibleDC(target);
    const HDC screen = GetDC(nullptr);
    const HBITMAP bitmap =
        CreateCompatibleBitmap(screen, area.right, area.bottom);
    ReleaseDC(nullptr, screen);
    HRESULT result = E_OUTOFMEMORY;
    if (memory != nullptr && bitmap != nullptr) {
        const HGDIOBJ old = SelectObject(memory, bitmap);
        SendMessageW(own, WM_PRINT, reinterpret_cast<WPARAM>(memory),
                     PRF_CLIENT | PRF_ERASEBKGND | PRF_CHILDREN | PRF_OWNED);
        const int mode = SetStretchBltMode(target, COLORONCOLOR);
        const BOOL copied = StretchBlt(target, bounds->left, bounds->top,
                                       bounds->right - bounds->left,
                                       bounds->bottom - bounds->top, memory, 0,
                                       0, area.right, area.bottom, SRCCOPY);
        SetStretchBltMode(target, mode);
        SelectObject(memory, old);
        result = copied != FALSE ? S_OK : E_FAIL;
    }
    if (bitmap != nullptr) {
        DeleteObject(bitmap);
    }
    if (memory != nullptr) {
        DeleteDC(memory);
    }
    return result;
}

STDMETHODIMP ControlPart::GetColorSet(DWORD, LONG, void*, DVTARGETDEVICE*, HDC,
                                      LOGPALETTE** const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = nullptr;
    return S_FALSE;
}

STDMETHODIMP ControlPart::SetAdvise(const DWORD aspect, const DWORD flags,
                                    IAdviseSink* const sink) {
    if (sink != nullptr) {
        sink->AddRef();
    }
    view_sink_ = ComPointer<IAdviseSink>(sink);
    view_aspect_ = aspect;
    view_flags_ = flags;
    return S_OK;
}

STDMETHODIMP ControlPart::GetAdvise(DWORD* const aspect, DWORD* const flags,
                                    IAdviseSink** const sink) {
    if (aspect != nullptr) {
        *aspect = view_aspect_;
    }
    if (flags != nullptr) {
        *flags = view_flags_;
    }
    if (sink != nullptr) {
        *sink = view_sink_.get();
        if (view_sink_) {
            view_sink_->AddRef();
        }
    }
    return S_OK;
}

STDMETHODIMP ControlPart::GetExtent(const DWORD aspect, LONG /*index*/,
                                    DVTARGETDEVICE* /*device*/,
                                    const LPSIZEL size) {
    return GetExtent(aspect, size);
}

// ----- The properties ----------------------------------------------------

STDMETHODIMP ControlPart::InitNew() {
    return begin(nullptr);
}

HRESULT ControlPart::load(PropertyStore& store) {
    const HRESULT result = begin(&store);
    if (SUCCEEDED(result)) {
        dirty_ = false;
    }
    return result;
}

HRESULT ControlPart::save(PropertyStore& store, const bool clear) {
    if (const HRESULT ready = begun(); FAILED(ready)) {
        return ready;
    }
    const HRESULT result = run([&](NativeEngine& engine, NativeError& error) {
        return engine.save_control(*control_, store, error);
    });
    if (FAILED(result)) {
        return result;
    }
    if (!store.write(kExtentX,
                     Value{static_cast<wfc::detail::Integer>(extent_.cx)}) ||
        !store.write(kExtentY,
                     Value{static_cast<wfc::detail::Integer>(extent_.cy)})) {
        return E_FAIL;
    }
    if (clear) {
        dirty_ = false;
    }
    return S_OK;
}

STDMETHODIMP ControlPart::Load(IPropertyBag* const bag, IErrorLog* /*log*/) {
    if (bag == nullptr) {
        return E_POINTER;
    }
    return guarded([&]() -> HRESULT {
        BagStore store(*bag);
        return load(store);
    });
}

STDMETHODIMP ControlPart::Save(IPropertyBag* const bag, const BOOL clear,
                               BOOL /*all*/) {
    if (bag == nullptr) {
        return E_POINTER;
    }
    return guarded([&]() -> HRESULT {
        BagStore store(*bag);
        return save(store, clear != FALSE);
    });
}

STDMETHODIMP ControlPart::Load(IStream* const stream) {
    if (stream == nullptr) {
        return E_POINTER;
    }
    return guarded([&]() -> HRESULT {
        StreamStore store;
        const HRESULT read = store.load(*stream);
        return FAILED(read) ? read : load(store);
    });
}

STDMETHODIMP ControlPart::Save(IStream* const stream, const BOOL clear) {
    if (stream == nullptr) {
        return E_POINTER;
    }
    return guarded([&]() -> HRESULT {
        StreamStore store;
        const HRESULT kept = save(store, false);
        const HRESULT result = FAILED(kept) ? kept : store.save(*stream);
        if (SUCCEEDED(result) && clear != FALSE) {
            dirty_ = false;
        }
        return result;
    });
}

namespace {
constexpr const wchar_t* kStorageStream = L"WfcControl";
}

STDMETHODIMP ControlPart::Load(IStorage* const storage) {
    if (storage == nullptr) {
        return E_POINTER;
    }
    ComPointer<IStream> stream;
    const HRESULT opened =
        storage->OpenStream(kStorageStream, nullptr,
                            STGM_READ | STGM_SHARE_EXCLUSIVE, 0, stream.put());
    return FAILED(opened) ? opened : Load(stream.get());
}

STDMETHODIMP ControlPart::Save(IStorage* const storage, BOOL /*same*/) {
    if (storage == nullptr) {
        return E_POINTER;
    }
    ComPointer<IStream> stream;
    const HRESULT made = storage->CreateStream(
        kStorageStream, STGM_CREATE | STGM_WRITE | STGM_SHARE_EXCLUSIVE, 0, 0,
        stream.put());
    return FAILED(made) ? made : Save(stream.get(), TRUE);
}

}  // namespace wfc::activex

#endif
