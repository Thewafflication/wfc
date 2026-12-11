// OLE drag and drop of the Win32 host (REQ-0114): the data object and the
// drop source of a drag this program starts, and the drop target of its
// windows. Included by win32_host.cpp.

namespace {

// VB6's own numbers for the registered formats it names.
constexpr long kVbLink = 0xBF00;  // vbCFLink
constexpr long kVbRtf = 0xBF01;   // vbCFRTF

[[nodiscard]] CLIPFORMAT clip_format(const long format) {
    const long wanted = format & 0xFFFF;
    if (wanted == kVbRtf) {
        return static_cast<CLIPFORMAT>(
            RegisterClipboardFormatW(L"Rich Text Format"));
    }
    if (wanted == kVbLink) {
        return static_cast<CLIPFORMAT>(RegisterClipboardFormatW(L"Link"));
    }
    return static_cast<CLIPFORMAT>(wanted);
}

[[nodiscard]] FORMATETC format_of(const CLIPFORMAT format) {
    return FORMATETC{
        format, nullptr, DVASPECT_CONTENT, -1,
        static_cast<DWORD>(format == CF_BITMAP ? TYMED_GDI : TYMED_HGLOBAL)};
}

[[nodiscard]] HGLOBAL global_of(const std::string& bytes) {
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT,
                                 std::max<std::size_t>(1U, bytes.size()));
    if (memory != nullptr) {
        if (void* at = GlobalLock(memory)) {
            std::memcpy(at, bytes.data(), bytes.size());
            GlobalUnlock(memory);
        }
    }
    return memory;
}

// The bitmap as a 24-bit DIB: its header, then its bits.
[[nodiscard]] std::string dib_of(const HBITMAP bitmap) {
    BITMAP shape{};
    if (bitmap == nullptr || GetObjectW(bitmap, sizeof(shape), &shape) == 0) {
        return {};
    }
    BITMAPINFOHEADER header{};
    header.biSize = sizeof(header);
    header.biWidth = shape.bmWidth;
    header.biHeight = std::abs(shape.bmHeight);
    header.biPlanes = 1;
    header.biBitCount = 24;
    const std::size_t stride =
        (static_cast<std::size_t>(shape.bmWidth) * 3U + 3U) & ~std::size_t{3U};
    const std::size_t size = stride * static_cast<std::size_t>(header.biHeight);
    header.biSizeImage = static_cast<DWORD>(size);
    std::string dib(sizeof(header) + size, '\0');
    BITMAPINFO info{};
    info.bmiHeader = header;
    const HDC screen = GetDC(nullptr);
    const int lines =
        GetDIBits(screen, bitmap, 0, static_cast<UINT>(header.biHeight),
                  dib.data() + sizeof(header), &info, DIB_RGB_COLORS);
    ReleaseDC(nullptr, screen);
    if (lines == 0) {
        return {};
    }
    std::memcpy(dib.data(), &header, sizeof(header));
    return dib;
}

// A .bmp file around a DIB.
[[nodiscard]] std::string bitmap_file(const std::string& dib) {
    BITMAPINFOHEADER header{};
    if (dib.size() < sizeof(header)) {
        return {};
    }
    std::memcpy(&header, dib.data(), sizeof(header));
    std::size_t colors = header.biClrUsed;
    if (colors == 0 && header.biBitCount <= 8) {
        colors = std::size_t{1} << header.biBitCount;
    }
    BITMAPFILEHEADER file{};
    file.bfType = 0x4D42;
    file.bfSize = static_cast<DWORD>(sizeof(file) + dib.size());
    file.bfOffBits = static_cast<DWORD>(
        sizeof(file) + header.biSize + colors * sizeof(RGBQUAD) +
        (header.biSize == sizeof(header) && header.biCompression == BI_BITFIELDS
             ? 12U
             : 0U));
    std::string bytes(reinterpret_cast<const char*>(&file), sizeof(file));
    return bytes + dib;
}

// The image of a picture file as a bitmap the caller owns.
[[nodiscard]] HBITMAP bitmap_from_file(const std::string& bytes) {
    IPicture* picture = gdi_load_picture(bytes);
    if (picture == nullptr) {
        return nullptr;
    }
    OLE_XSIZE_HIMETRIC width = 0;
    OLE_YSIZE_HIMETRIC height = 0;
    picture->get_Width(&width);
    picture->get_Height(&height);
    const HDC screen = GetDC(nullptr);
    const int across =
        std::max(1, MulDiv(width, GetDeviceCaps(screen, LOGPIXELSX), 2540));
    const int down =
        std::max(1, MulDiv(height, GetDeviceCaps(screen, LOGPIXELSY), 2540));
    const HDC memory = CreateCompatibleDC(screen);
    const HBITMAP bitmap = CreateCompatibleBitmap(screen, across, down);
    const HGDIOBJ old = SelectObject(memory, bitmap);
    const RECT area{0, 0, across, down};
    FillRect(memory, &area, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
    picture->Render(memory, 0, 0, across, down, 0, height, width, -height,
                    nullptr);
    SelectObject(memory, old);
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);
    picture->Release();
    return bitmap;
}

// File names, each ended by a zero, as CF_HDROP data.
[[nodiscard]] std::string drop_files(const std::string& names) {
    const std::wstring wide = widen(names);
    DROPFILES header{};
    header.pFiles = sizeof(header);
    header.fWide = TRUE;
    std::string bytes(reinterpret_cast<const char*>(&header), sizeof(header));
    bytes.append(reinterpret_cast<const char*>(wide.data()),
                 wide.size() * sizeof(wchar_t));
    bytes.append(2U * sizeof(wchar_t), '\0');
    return bytes;
}

}  // namespace

// Outside the anonymous namespace: Win32DropTarget, declared in the header,
// derives from it.
template <typename Interface>
class ComObject : public Interface {
public:
    ComObject() = default;
    ComObject(const ComObject&) = delete;
    ComObject& operator=(const ComObject&) = delete;
    virtual ~ComObject() = default;
    STDMETHODIMP QueryInterface(REFIID wanted, void** object) override {
        if (object == nullptr) {
            return E_POINTER;
        }
        if (IsEqualIID(wanted, IID_IUnknown) ||
            IsEqualIID(wanted, __uuidof(Interface))) {
            *object = static_cast<Interface*>(this);
            AddRef();
            return S_OK;
        }
        *object = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return ++references_; }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG left = --references_;
        if (left == 0) {
            delete this;
        }
        return left;
    }

private:
    ULONG references_{1};
};

namespace {

// The data a drag of this program offers; a format without data yet asks the
// program for it.
class DragData final : public ComObject<IDataObject> {
public:
    DragData(OleData data, OleDragSite* site)
        : data_(std::move(data)), site_(site) {}
    // The drag is over: late formats can no longer be asked for.
    void detach() { site_ = nullptr; }

    STDMETHODIMP GetData(FORMATETC* wanted, STGMEDIUM* medium) override {
        if (wanted == nullptr || medium == nullptr) {
            return E_POINTER;
        }
        OleItem* item = find(*wanted);
        if (item == nullptr) {
            return DV_E_FORMATETC;
        }
        if (item->late) {
            if (site_ == nullptr) {
                return DV_E_FORMATETC;
            }
            item->data = site_->late_data(item->format);
            item->late = false;
            const long format = item->format & 0xFFFF;
            item->text =
                format == CF_TEXT || format == CF_OEMTEXT || format == kVbRtf;
        }
        *medium = STGMEDIUM{};
        const CLIPFORMAT format = clip_format(item->format);
        if (format == CF_BITMAP) {
            medium->tymed = TYMED_GDI;
            medium->hBitmap = bitmap_from_file(item->data);
            return medium->hBitmap != nullptr ? S_OK : DV_E_FORMATETC;
        }
        std::string bytes = item->data;
        if (format == CF_DIB) {
            const HBITMAP bitmap = bitmap_from_file(item->data);
            bytes = dib_of(bitmap);
            if (bitmap != nullptr) {
                DeleteObject(bitmap);
            }
        } else if (format == CF_HDROP) {
            bytes = drop_files(item->data);
        } else if (item->text) {
            bytes.push_back('\0');
        }
        medium->tymed = TYMED_HGLOBAL;
        medium->hGlobal = global_of(bytes);
        return medium->hGlobal != nullptr ? S_OK : STG_E_MEDIUMFULL;
    }
    STDMETHODIMP GetDataHere(FORMATETC*, STGMEDIUM*) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP QueryGetData(FORMATETC* wanted) override {
        return wanted != nullptr && find(*wanted) != nullptr ? S_OK
                                                             : DV_E_FORMATETC;
    }
    STDMETHODIMP GetCanonicalFormatEtc(FORMATETC*, FORMATETC* result) override {
        if (result != nullptr) {
            result->ptd = nullptr;
        }
        return E_NOTIMPL;
    }
    STDMETHODIMP SetData(FORMATETC*, STGMEDIUM*, BOOL) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP EnumFormatEtc(DWORD direction,
                               IEnumFORMATETC** result) override {
        if (direction != DATADIR_GET) {
            return E_NOTIMPL;
        }
        std::vector<FORMATETC> formats;
        for (const auto& item : data_) {
            formats.push_back(format_of(clip_format(item.format)));
        }
        return SHCreateStdEnumFmtEtc(static_cast<UINT>(formats.size()),
                                     formats.data(), result);
    }
    STDMETHODIMP DAdvise(FORMATETC*, DWORD, IAdviseSink*, DWORD*) override {
        return OLE_E_ADVISENOTSUPPORTED;
    }
    STDMETHODIMP DUnadvise(DWORD) override { return OLE_E_ADVISENOTSUPPORTED; }
    STDMETHODIMP EnumDAdvise(IEnumSTATDATA**) override {
        return OLE_E_ADVISENOTSUPPORTED;
    }

private:
    [[nodiscard]] OleItem* find(const FORMATETC& wanted) {
        for (auto& item : data_) {
            const FORMATETC own = format_of(clip_format(item.format));
            if (own.cfFormat == wanted.cfFormat &&
                (own.tymed & wanted.tymed) != 0 &&
                wanted.dwAspect == DVASPECT_CONTENT) {
                return &item;
            }
        }
        return nullptr;
    }

    OleData data_;
    OleDragSite* site_;
};

// Ends the drag when the button is released, as VB6 does: a drag started
// without a button waits for one.
class DragSource final : public ComObject<IDropSource> {
public:
    explicit DragSource(OleDragSite& site) : site_(site) {}

    STDMETHODIMP QueryContinueDrag(BOOL escape, DWORD keys) override {
        if (escape != FALSE || site_.failed()) {
            return DRAGDROP_S_CANCEL;
        }
        if ((keys & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)) != 0) {
            pressed_ = true;
            return S_OK;
        }
        return pressed_ ? DRAGDROP_S_DROP : S_OK;
    }
    STDMETHODIMP GiveFeedback(DWORD effect) override {
        return site_.give_feedback(static_cast<long>(effect & 0x7FFFFFFFU))
                   ? DRAGDROP_S_USEDEFAULTCURSORS
                   : S_OK;
    }

private:
    OleDragSite& site_;
    bool pressed_{false};
};

// What a drop target reads of the data dragged over it.
class DataReader final : public OleReader {
public:
    explicit DataReader(IDataObject& data) : data_(data) {}

    [[nodiscard]] bool has(const long format) override {
        FORMATETC wanted = format_of(clip_format(format));
        return data_.QueryGetData(&wanted) == S_OK;
    }
    [[nodiscard]] std::optional<std::string> get(const long format) override {
        const CLIPFORMAT native = clip_format(format);
        FORMATETC wanted = format_of(native);
        STGMEDIUM medium{};
        if (FAILED(data_.GetData(&wanted, &medium))) {
            return std::nullopt;
        }
        std::string bytes;
        if (medium.tymed == TYMED_GDI) {
            bytes = bitmap_file(dib_of(medium.hBitmap));
        } else if (medium.tymed == TYMED_HGLOBAL && native == CF_HDROP) {
            const auto files = static_cast<HDROP>(medium.hGlobal);
            const UINT count = DragQueryFileW(files, 0xFFFFFFFFU, nullptr, 0);
            for (UINT i = 0; i < count; ++i) {
                std::wstring name(DragQueryFileW(files, i, nullptr, 0), L'\0');
                DragQueryFileW(files, i, name.data(),
                               static_cast<UINT>(name.size()) + 1U);
                bytes += narrow(name);
                bytes.push_back('\0');
            }
        } else if (medium.tymed == TYMED_HGLOBAL) {
            if (const void* at = GlobalLock(medium.hGlobal)) {
                bytes.assign(static_cast<const char*>(at),
                             GlobalSize(medium.hGlobal));
                GlobalUnlock(medium.hGlobal);
            }
            if (native == CF_DIB) {
                bytes = bitmap_file(bytes);
            }
        }
        ReleaseStgMedium(&medium);
        return bytes;
    }

private:
    IDataObject& data_;
};

}  // namespace

// The drop target of one top-level window: it finds the control under the
// pointer and tells the program about it.
class Win32DropTarget final : public ComObject<IDropTarget> {
public:
    Win32DropTarget(Win32Host& host, const HWND window)
        : host_(host), window_(window) {}

    STDMETHODIMP DragEnter(IDataObject* data, DWORD keys, POINTL at,
                           DWORD* effect) override {
        forget();
        if (data != nullptr) {
            data->AddRef();
            data_ = data;
        }
        return DragOver(keys, at, effect);
    }
    STDMETHODIMP DragOver(DWORD keys, POINTL at, DWORD* effect) override {
        if (effect == nullptr) {
            return E_POINTER;
        }
        const long allowed = static_cast<long>(*effect & 7U);
        *effect = DROPEFFECT_NONE;
        if (data_ == nullptr || host_.ole_site_ == nullptr ||
            host_.accepting_ == 0) {
            return S_OK;
        }
        const Hit hit = hit_at(at);
        int state = 2;
        if (hit.window != over_) {
            leave(keys);
            over_ = hit.window;
            state = 0;
        }
        if (over_ == kNoWindow) {
            return S_OK;
        }
        DataReader reader(*data_);
        *effect = static_cast<DWORD>(
            host_.ole_site_->drag_over(over_, reader, allowed, buttons(keys),
                                       shift(keys), hit.x, hit.y, state) &
            allowed);
        keys_ = keys;
        host_.ole_happened();
        return S_OK;
    }
    STDMETHODIMP DragLeave() override {
        leave(keys_);
        forget();
        return S_OK;
    }
    STDMETHODIMP Drop(IDataObject* data, DWORD keys, POINTL at,
                      DWORD* effect) override {
        if (effect == nullptr) {
            return E_POINTER;
        }
        const long allowed = static_cast<long>(*effect & 7U);
        *effect = DROPEFFECT_NONE;
        const Hit hit = hit_at(at);
        if (data != nullptr && over_ != kNoWindow && hit.window == over_ &&
            host_.ole_site_ != nullptr && host_.accepting_ != 0) {
            DataReader reader(*data);
            *effect = static_cast<DWORD>(host_.ole_site_->drag_drop(
                over_, reader, allowed, buttons(keys), shift(keys), hit.x,
                hit.y));
            host_.ole_happened();
        }
        over_ = kNoWindow;
        forget();
        return S_OK;
    }
    // The window is going away.
    void revoke() { RevokeDragDrop(window_); }

private:
    struct Hit {
        WindowId window{kNoWindow};
        double x{0.0};
        double y{0.0};
    };

    [[nodiscard]] Hit hit_at(const POINTL& at) const {
        const POINT screen{at.x, at.y};
        HWND under = WindowFromPoint(screen);
        while (under != nullptr && Win32Support::id_of(under) == kNoWindow) {
            under = GetParent(under);
        }
        if (under == nullptr) {
            return {};
        }
        POINT inside = screen;
        ScreenToClient(under, &inside);
        Hit hit;
        hit.window = Win32Support::id_of(under);
        if (const auto* entry = host_.find(hit.window);
            entry != nullptr && entry->is_form) {
            inside.x -= entry->off_x;
            inside.y -= entry->off_y;
        }
        hit.x = static_cast<double>(inside.x) * 1440.0 /
                static_cast<double>(host_.dpi_x_);
        hit.y = static_cast<double>(inside.y) * 1440.0 /
                static_cast<double>(host_.dpi_y_);
        double left = 0.0;
        double top = 0.0;
        if (const WindowId light =
                host_.lightweight_at(hit.window, hit.x, hit.y, left, top);
            light != kNoWindow) {
            // VB6 places a windowless control on whole pixels.
            const auto whole = [](const double twips, const long dpi) {
                const double pixel = 1440.0 / static_cast<double>(dpi);
                return std::round(twips / pixel) * pixel;
            };
            hit.window = light;
            hit.x -= whole(left, host_.dpi_x_);
            hit.y -= whole(top, host_.dpi_y_);
        }
        return hit;
    }
    [[nodiscard]] static long buttons(const DWORD keys) {
        return ((keys & MK_LBUTTON) != 0 ? 1L : 0L) |
               ((keys & MK_RBUTTON) != 0 ? 2L : 0L) |
               ((keys & MK_MBUTTON) != 0 ? 4L : 0L);
    }
    [[nodiscard]] static long shift(const DWORD keys) {
        return ((keys & MK_SHIFT) != 0 ? 1L : 0L) |
               ((keys & MK_CONTROL) != 0 ? 2L : 0L) |
               ((keys & MK_ALT) != 0 ? 4L : 0L);
    }
    void leave(const DWORD keys) {
        const WindowId left = std::exchange(over_, kNoWindow);
        if (left == kNoWindow || data_ == nullptr ||
            host_.ole_site_ == nullptr || host_.accepting_ == 0) {
            return;
        }
        DataReader reader(*data_);
        static_cast<void>(host_.ole_site_->drag_over(
            left, reader, 0, buttons(keys), shift(keys), 0.0, 0.0, 1));
        host_.ole_happened();
    }
    void forget() {
        if (data_ != nullptr) {
            data_->Release();
            data_ = nullptr;
        }
        over_ = kNoWindow;
    }

    Win32Host& host_;
    HWND window_;
    IDataObject* data_{nullptr};
    WindowId over_{kNoWindow};
    DWORD keys_{0};
};

void Win32Host::ole_happened() {
    // Wakes the program's loop, so what a handler drew or changed shows.
    if (queue_.empty() || queue_.back().name != "WfcOle") {
        queue(UiEvent{kNoWindow, "WfcOle", {}});
    }
}

void Win32Host::accept_ole_drops(const WindowId window) {
    const auto* entry = find(window);
    while (entry != nullptr && entry->hwnd == nullptr) {
        entry = find(entry->parent);
    }
    if (entry == nullptr) {
        return;
    }
    const HWND top = GetAncestor(entry->hwnd, GA_ROOT);
    if (top == nullptr || drop_targets_.contains(top)) {
        return;
    }
    if (!ole_ready_) {
        ole_ready_ = SUCCEEDED(OleInitialize(nullptr));
    }
    auto* target = new Win32DropTarget(*this, top);
    if (ole_ready_ && SUCCEEDED(RegisterDragDrop(top, target))) {
        drop_targets_.emplace(top, target);
    } else {
        target->Release();
    }
}

void Win32Host::refuse_ole_drops(HWND__* top) {
    const auto found = drop_targets_.find(top);
    if (found == drop_targets_.end()) {
        return;
    }
    Win32DropTarget* target = found->second;
    drop_targets_.erase(found);
    target->revoke();
    target->Release();
}

void Win32Host::set_ole_source(const WindowId window, const bool automatic) {
    if (auto* entry = find(window)) {
        entry->ole_source = automatic;
    }
}

long Win32Host::ole_drag(const WindowId window, const OleData& data,
                         const long allowed) {
    static_cast<void>(window);
    if (ole_site_ == nullptr) {
        return 0;
    }
    if (!ole_ready_) {
        ole_ready_ = SUCCEEDED(OleInitialize(nullptr));
    }
    ReleaseCapture();
    auto* offered = new DragData(data, ole_site_);
    auto* source = new DragSource(*ole_site_);
    DWORD effect = DROPEFFECT_NONE;
    ++accepting_;
    const HRESULT status =
        DoDragDrop(offered, source, static_cast<DWORD>(allowed) & 7U, &effect);
    --accepting_;
    offered->detach();
    offered->Release();
    source->Release();
    press_target_ = kNoWindow;
    last_click_target_ = kNoWindow;
    return status == DRAGDROP_S_DROP ? static_cast<long>(effect & 7U) : 0;
}

long Win32Host::text_position(const WindowId window, const double x,
                              const double y) const {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr ||
        entry->kind != "TextBox") {
        return -1;
    }
    const int across =
        static_cast<int>(x * static_cast<double>(dpi_x_) / 1440.0);
    const int down = static_cast<int>(y * static_cast<double>(dpi_y_) / 1440.0);
    const LRESULT found =
        SendMessageW(entry->hwnd, EM_CHARFROMPOS, 0, MAKELPARAM(across, down));
    return found == -1 ? -1 : static_cast<long>(LOWORD(found));
}
