// What makes an object of an ActiveX DLL a control (ADR-0015): the OLE
// interfaces through which a container of another program shows a UserControl,
// gives it a place and the focus, and keeps its properties. Windows only;
// include it after <windows.h>.
#pragma once

#include <ocidl.h>
#include <olectl.h>

#include <map>
#include <optional>
#include <string>

#include "../interpreter/native_engine.hpp"
#include "objects.hpp"

namespace wfc::activex {

// IPropertyNotifySink: the container hears which property changed.
class NotifyPoint final : public IConnectionPoint {
public:
    // `container` is the object the point belongs to; it counts for both.
    explicit NotifyPoint(IConnectionPointContainer& container)
        : container_(container) {}
    ~NotifyPoint();
    NotifyPoint(const NotifyPoint&) = delete;
    NotifyPoint& operator=(const NotifyPoint&) = delete;

    void changed(DISPID id);

    STDMETHODIMP QueryInterface(REFIID wanted, void** result) override;
    STDMETHODIMP_(ULONG) AddRef() override { return container_.AddRef(); }
    STDMETHODIMP_(ULONG) Release() override { return container_.Release(); }
    STDMETHODIMP GetConnectionInterface(IID* result) override;
    STDMETHODIMP GetConnectionPointContainer(
        IConnectionPointContainer** result) override;
    STDMETHODIMP Advise(IUnknown* sink, DWORD* cookie) override;
    STDMETHODIMP Unadvise(DWORD cookie) override;
    STDMETHODIMP EnumConnections(IEnumConnections** result) override;

private:
    IConnectionPointContainer& container_;
    std::map<DWORD, IPropertyNotifySink*> sinks_;
    DWORD next_{1};
};

class ControlPart final : public IOleObject,
                          public IOleControl,
                          public IOleInPlaceObject,
                          public IOleInPlaceActiveObject,
                          public IViewObject2,
                          public IPersistStreamInit,
                          public IPersistStorage,
                          public IPersistPropertyBag {
public:
    // `object` is the whole object, which lives at least as long.
    ControlPart(Server& server, const ComClass& type,
                std::shared_ptr<wfc::detail::InstanceData> control,
                IConnectionPointContainer& object);
    ~ControlPart();
    ControlPart(const ControlPart&) = delete;
    ControlPart& operator=(const ControlPart&) = delete;

    // The pointer for one of the interfaces above, null for others. Not a new
    // reference.
    [[nodiscard]] void* find(REFIID wanted);
    [[nodiscard]] NotifyPoint& notifies() { return notifies_; }

    // What happens in the program.
    void property_changed(const std::string& name);
    void resized(double width, double height);
    void focus_moved(bool inside);

    STDMETHODIMP QueryInterface(REFIID wanted, void** result) override {
        return object_.QueryInterface(wanted, result);
    }
    STDMETHODIMP_(ULONG) AddRef() override { return object_.AddRef(); }
    STDMETHODIMP_(ULONG) Release() override { return object_.Release(); }

    // IOleObject
    STDMETHODIMP SetClientSite(IOleClientSite* site) override;
    STDMETHODIMP GetClientSite(IOleClientSite** result) override;
    STDMETHODIMP SetHostNames(LPCOLESTR, LPCOLESTR) override { return S_OK; }
    STDMETHODIMP Close(DWORD save) override;
    STDMETHODIMP SetMoniker(DWORD, IMoniker*) override { return E_NOTIMPL; }
    STDMETHODIMP GetMoniker(DWORD, DWORD, IMoniker** result) override;
    STDMETHODIMP InitFromData(IDataObject*, BOOL, DWORD) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP GetClipboardData(DWORD, IDataObject** result) override;
    STDMETHODIMP DoVerb(LONG verb, LPMSG message, IOleClientSite* site,
                        LONG index, HWND parent, LPCRECT place) override;
    STDMETHODIMP EnumVerbs(IEnumOLEVERB** result) override;
    STDMETHODIMP Update() override { return S_OK; }
    STDMETHODIMP IsUpToDate() override { return S_OK; }
    STDMETHODIMP GetUserClassID(CLSID* result) override;
    STDMETHODIMP GetUserType(DWORD form, LPOLESTR* result) override;
    STDMETHODIMP SetExtent(DWORD aspect, SIZEL* size) override;
    STDMETHODIMP GetExtent(DWORD aspect, SIZEL* size) override;
    STDMETHODIMP Advise(IAdviseSink* sink, DWORD* cookie) override;
    STDMETHODIMP Unadvise(DWORD cookie) override;
    STDMETHODIMP EnumAdvise(IEnumSTATDATA** result) override;
    STDMETHODIMP GetMiscStatus(DWORD aspect, DWORD* status) override;
    STDMETHODIMP SetColorScheme(LOGPALETTE*) override { return E_NOTIMPL; }

    // IOleControl
    STDMETHODIMP GetControlInfo(CONTROLINFO* info) override;
    STDMETHODIMP OnMnemonic(MSG*) override { return S_OK; }
    STDMETHODIMP OnAmbientPropertyChange(DISPID id) override;
    STDMETHODIMP FreezeEvents(BOOL) override { return S_OK; }

    // IOleWindow, IOleInPlaceObject, IOleInPlaceActiveObject
    STDMETHODIMP GetWindow(HWND* result) override;
    STDMETHODIMP ContextSensitiveHelp(BOOL) override { return S_OK; }
    STDMETHODIMP InPlaceDeactivate() override;
    STDMETHODIMP UIDeactivate() override;
    STDMETHODIMP SetObjectRects(LPCRECT place, LPCRECT clip) override;
    STDMETHODIMP ReactivateAndUndo() override { return INPLACE_E_NOTUNDOABLE; }
    STDMETHODIMP TranslateAccelerator(LPMSG message) override;
    STDMETHODIMP OnFrameWindowActivate(BOOL) override { return S_OK; }
    STDMETHODIMP OnDocWindowActivate(BOOL) override { return S_OK; }
    STDMETHODIMP ResizeBorder(LPCRECT, IOleInPlaceUIWindow*, BOOL) override {
        return S_OK;
    }
    STDMETHODIMP EnableModeless(BOOL) override { return S_OK; }

    // IViewObject2
    STDMETHODIMP Draw(DWORD aspect, LONG index, void* reserved,
                      DVTARGETDEVICE* device, HDC information, HDC target,
                      LPCRECTL bounds, LPCRECTL window_bounds,
                      BOOL(STDMETHODCALLTYPE* go_on)(ULONG_PTR),
                      ULONG_PTR argument) override;
    STDMETHODIMP GetColorSet(DWORD, LONG, void*, DVTARGETDEVICE*, HDC,
                             LOGPALETTE** result) override;
    STDMETHODIMP Freeze(DWORD, LONG, void*, DWORD*) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP Unfreeze(DWORD) override { return E_NOTIMPL; }
    STDMETHODIMP SetAdvise(DWORD aspect, DWORD flags,
                           IAdviseSink* sink) override;
    STDMETHODIMP GetAdvise(DWORD* aspect, DWORD* flags,
                           IAdviseSink** sink) override;
    STDMETHODIMP GetExtent(DWORD aspect, LONG index, DVTARGETDEVICE* device,
                           LPSIZEL size) override;

    // IPersist and what follows from it
    STDMETHODIMP GetClassID(CLSID* result) override {
        return GetUserClassID(result);
    }
    STDMETHODIMP IsDirty() override { return dirty_ ? S_OK : S_FALSE; }
    STDMETHODIMP InitNew() override;
    STDMETHODIMP Load(IStream* stream) override;
    STDMETHODIMP Save(IStream* stream, BOOL clear) override;
    STDMETHODIMP GetSizeMax(ULARGE_INTEGER*) override { return E_NOTIMPL; }
    STDMETHODIMP Load(IPropertyBag* bag, IErrorLog* log) override;
    STDMETHODIMP Save(IPropertyBag* bag, BOOL clear, BOOL all) override;
    STDMETHODIMP InitNew(IStorage*) override { return InitNew(); }
    STDMETHODIMP Load(IStorage* storage) override;
    STDMETHODIMP Save(IStorage* storage, BOOL same) override;
    STDMETHODIMP SaveCompleted(IStorage*) override { return S_OK; }
    STDMETHODIMP HandsOffStorage() override { return S_OK; }

private:
    using Work = std::function<bool(wfc::detail::NativeEngine&,
                                    wfc::detail::NativeError&)>;
    [[nodiscard]] HRESULT run(const Work& work);
    // InitProperties or ReadProperties; once.
    [[nodiscard]] HRESULT begin(wfc::detail::PropertyStore* store);
    // The ambient values, once; a container that shows the control without
    // one of them gets no InitProperties, as in Visual Basic.
    [[nodiscard]] HRESULT begun();
    [[nodiscard]] HRESULT load(wfc::detail::PropertyStore& store);
    [[nodiscard]] HRESULT save(wfc::detail::PropertyStore& store, bool clear);
    [[nodiscard]] HRESULT size_to(SIZE pixels);
    [[nodiscard]] HRESULT activate(bool with_focus);
    void place_window();
    [[nodiscard]] HWND window(bool inner);
    [[nodiscard]] wfc::detail::AmbientProperties ambient();
    void tell_focus(bool inside);

    Server& server_;
    const ComClass& type_;
    std::shared_ptr<wfc::detail::InstanceData> control_;
    IConnectionPointContainer& object_;
    NotifyPoint notifies_;
    ComPointer<IOleClientSite> site_;
    ComPointer<IOleInPlaceSite> in_place_;
    ComPointer<IOleInPlaceFrame> frame_;
    ComPointer<IOleAdviseHolder> advises_;
    ComPointer<IAdviseSink> view_sink_;
    DWORD view_aspect_{};
    DWORD view_flags_{};
    SIZEL extent_{};  // hundredths of a millimetre
    RECT place_{};    // in the container's window
    RECT clip_{};
    bool prepared_{};
    bool started_{};
    bool active_{};
    bool ui_active_{};
    bool dirty_{};
};

}  // namespace wfc::activex
