// What a screen reader learns of the Win32 host's windows beyond the standard
// controls' own answers (REQ-0322). Image, Shape and Line have no window, so
// the window they are drawn in reports them as its children; the items of a
// list with check boxes report their check; a FlatScrollBar, which draws
// itself, reports its role and value; a DTPicker and a MonthView report their
// date; a control without a caption is named by its ToolTipText. Nothing here
// runs before a program asks for it. Included by win32_host.cpp.

namespace {

// Defined here, for the import libraries of Wine have them elsewhere.
constexpr GUID kAccessibleId{0x618736E0,
                             0x3C3D,
                             0x11CF,
                             {0x81, 0x0C, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71}};
constexpr GUID kServicesClass{0xB5F8350B,
                              0x0548,
                              0x48B1,
                              {0xA6, 0xEE, 0x88, 0xBD, 0x00, 0xB4, 0xA5, 0xE7}};
constexpr GUID kServicesId{0x6E26E776,
                           0x04F0,
                           0x495D,
                           {0x80, 0xE4, 0x33, 0x30, 0x35, 0x2E, 0x31, 0x69}};
constexpr GUID kNameProperty{0x608D3DF8,
                             0x8128,
                             0x4AA7,
                             {0xA4, 0x28, 0xF5, 0x5E, 0x49, 0x26, 0x72, 0x91}};
constexpr GUID kRoleProperty{0xCB905FF2,
                             0x7BD1,
                             0x4C05,
                             {0xB3, 0xC8, 0xE6, 0xC2, 0x41, 0x36, 0x4D, 0x70}};

// oleacc.dll, loaded when the first program asks.
struct AccessLibrary {
    using Create = HRESULT(WINAPI*)(HWND, LONG, REFIID, void**);
    using Answer = LRESULT(WINAPI*)(REFIID, WPARAM, IUnknown*);
    Create create{nullptr};
    Answer answer{nullptr};

    static const AccessLibrary& get() {
        static const AccessLibrary library = [] {
            AccessLibrary loaded;
            if (const HMODULE module = LoadLibraryW(L"oleacc.dll")) {
                loaded.create =
                    reinterpret_cast<Create>(reinterpret_cast<void (*)()>(
                        GetProcAddress(module, "CreateStdAccessibleObject")));
                loaded.answer =
                    reinterpret_cast<Answer>(reinterpret_cast<void (*)()>(
                        GetProcAddress(module, "LresultFromObject")));
            }
            return loaded;
        }();
        return library;
    }
};

// Gives a window's accessible object a name or a role of its own; an empty
// name and the role 0 take them back.
// (Wine's declaration takes a name that is not const.)
void annotate(const HWND hwnd, std::wstring name, const long role) {
    IAccPropServices* services = nullptr;
    if (FAILED(CoCreateInstance(kServicesClass, nullptr, CLSCTX_INPROC_SERVER,
                                kServicesId,
                                reinterpret_cast<void**>(&services))) ||
        services == nullptr) {
        return;
    }
    const auto client = static_cast<DWORD>(OBJID_CLIENT);
    MSAAPROPID property = kNameProperty;
    if (name.empty()) {
        services->ClearHwndProps(hwnd, client, CHILDID_SELF, &property, 1);
    } else {
        services->SetHwndPropStr(hwnd, client, CHILDID_SELF, property,
                                 name.data());
    }
    property = kRoleProperty;
    if (role != 0) {
        VARIANT value{};
        value.vt = VT_I4;
        value.lVal = role;
        services->SetHwndProp(hwnd, client, CHILDID_SELF, property, value);
    } else {
        services->ClearHwndProps(hwnd, client, CHILDID_SELF, &property, 1);
    }
    services->Release();
}

}  // namespace

// The accessible object of one window. Everything it has no better answer for
// comes from the system's object of the same window.
class WindowAccess final : public IAccessible,
                           public IEnumVARIANT,
                           public IOleWindow {
public:
    WindowAccess(std::shared_ptr<Win32Host*> host, const WindowId window,
                 const HWND hwnd, IAccessible* standard)
        : host_(std::move(host)),
          window_(window),
          hwnd_(hwnd),
          standard_(standard) {
        standard_->QueryInterface(IID_IEnumVARIANT,
                                  reinterpret_cast<void**>(&others_));
    }
    WindowAccess(const WindowAccess&) = delete;
    WindowAccess& operator=(const WindowAccess&) = delete;

    // True for a window that reports more than the system knows of it.
    [[nodiscard]] static bool wanted(const Win32Host& host,
                                     const Win32Host::Entry& entry) {
        return entry.check_list || flat_bar(entry) || date_picker(entry) ||
               entry.kind == "MonthView" || !drawn_in(host, entry.id).empty();
    }

    // IUnknown.
    STDMETHODIMP QueryInterface(REFIID wanted, void** out) override {
        if (out == nullptr) {
            return E_POINTER;
        }
        if (IsEqualGUID(wanted, IID_IUnknown) ||
            IsEqualGUID(wanted, IID_IDispatch) ||
            IsEqualGUID(wanted, kAccessibleId)) {
            *out = static_cast<IAccessible*>(this);
        } else if (IsEqualGUID(wanted, IID_IEnumVARIANT)) {
            *out = static_cast<IEnumVARIANT*>(this);
        } else if (IsEqualGUID(wanted, IID_IOleWindow)) {
            *out = static_cast<IOleWindow*>(this);
        } else {
            *out = nullptr;
            return E_NOINTERFACE;
        }
        AddRef();
        return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override {
        return static_cast<ULONG>(InterlockedIncrement(&references_));
    }
    STDMETHODIMP_(ULONG) Release() override {
        const LONG left = InterlockedDecrement(&references_);
        if (left == 0) {
            delete this;
        }
        return static_cast<ULONG>(left);
    }

    // IDispatch.
    STDMETHODIMP GetTypeInfoCount(UINT* count) override {
        return standard_->GetTypeInfoCount(count);
    }
    STDMETHODIMP GetTypeInfo(const UINT index, const LCID locale,
                             ITypeInfo** info) override {
        return standard_->GetTypeInfo(index, locale, info);
    }
    STDMETHODIMP GetIDsOfNames(REFIID reserved, LPOLESTR* names,
                               const UINT count, const LCID locale,
                               DISPID* ids) override {
        return standard_->GetIDsOfNames(reserved, names, count, locale, ids);
    }
    STDMETHODIMP Invoke(const DISPID member, REFIID reserved, const LCID locale,
                        const WORD flags, DISPPARAMS* arguments,
                        VARIANT* result, EXCEPINFO* exception,
                        UINT* wrong) override {
        // The type information describes IAccessible, so it calls this one.
        ITypeInfo* info = nullptr;
        HRESULT status = standard_->GetTypeInfo(0, locale, &info);
        if (FAILED(status) || info == nullptr) {
            return FAILED(status) ? status : E_NOTIMPL;
        }
        static_cast<void>(reserved);
        status = info->Invoke(static_cast<IAccessible*>(this), member, flags,
                              arguments, result, exception, wrong);
        info->Release();
        return status;
    }

    // IOleWindow.
    STDMETHODIMP GetWindow(HWND* hwnd) override {
        if (hwnd == nullptr) {
            return E_POINTER;
        }
        *hwnd = hwnd_;
        return S_OK;
    }
    STDMETHODIMP ContextSensitiveHelp(BOOL) override { return E_NOTIMPL; }

    // IEnumVARIANT: the drawn controls, then the system's children.
    STDMETHODIMP Next(const ULONG count, VARIANT* out,
                      ULONG* fetched) override {
        if (out == nullptr) {
            return E_POINTER;
        }
        ULONG got = 0;
        const auto drawn = children();
        while (got < count && next_ < drawn.size()) {
            out[got].vt = VT_I4;
            out[got].lVal = static_cast<LONG>(drawn[next_]);
            ++next_;
            ++got;
        }
        if (got < count && others_ != nullptr) {
            ULONG more = 0;
            if (SUCCEEDED(others_->Next(count - got, out + got, &more))) {
                got += more;
            }
        }
        if (fetched != nullptr) {
            *fetched = got;
        }
        return got == count ? S_OK : S_FALSE;
    }
    STDMETHODIMP Skip(const ULONG count) override {
        const auto left = static_cast<ULONG>(
            children().size() - std::min(next_, children().size()));
        const ULONG drawn = std::min(count, left);
        next_ += drawn;
        if (drawn == count) {
            return S_OK;
        }
        return others_ != nullptr ? others_->Skip(count - drawn) : S_FALSE;
    }
    STDMETHODIMP Reset() override {
        next_ = 0;
        return others_ != nullptr ? others_->Reset() : S_OK;
    }
    STDMETHODIMP Clone(IEnumVARIANT** out) override {
        if (out == nullptr) {
            return E_POINTER;
        }
        *out = nullptr;
        IAccessible* standard = nullptr;
        const HRESULT status =
            AccessLibrary::get().create(hwnd_, OBJID_CLIENT, kAccessibleId,
                                        reinterpret_cast<void**>(&standard));
        if (FAILED(status) || standard == nullptr) {
            return FAILED(status) ? status : E_FAIL;
        }
        auto* copy = new WindowAccess(host_, window_, hwnd_, standard);
        copy->Reset();
        if (next_ != 0) {
            copy->Skip(static_cast<ULONG>(next_));
        }
        *out = copy;
        return S_OK;
    }

    // IAccessible.
    STDMETHODIMP get_accParent(IDispatch** parent) override {
        return standard_->get_accParent(parent);
    }
    STDMETHODIMP get_accChildCount(LONG* count) override {
        const HRESULT status = standard_->get_accChildCount(count);
        if (SUCCEEDED(status)) {
            *count += static_cast<LONG>(children().size());
        }
        return status;
    }
    STDMETHODIMP get_accChild(const VARIANT child, IDispatch** out) override {
        if (drawn(child) != nullptr) {
            *out = nullptr;
            return S_FALSE;  // a child without an object of its own
        }
        return standard_->get_accChild(child, out);
    }
    STDMETHODIMP get_accName(const VARIANT child, BSTR* name) override {
        if (const auto* entry = drawn(child)) {
            *name = entry->tip.empty()
                        ? nullptr
                        : SysAllocString(widen(entry->tip).c_str());
            return *name != nullptr ? S_OK : S_FALSE;
        }
        return standard_->get_accName(child, name);
    }
    STDMETHODIMP get_accValue(const VARIANT child, BSTR* value) override {
        if (drawn(child) != nullptr) {
            return nothing(value);
        }
        const auto* entry =
            child.vt == VT_I4 && child.lVal == CHILDID_SELF ? self() : nullptr;
        if (entry != nullptr && flat_bar(*entry)) {
            // In percent, as the system reports a scroll bar.
            SCROLLINFO info{};
            info.cbSize = sizeof(info);
            info.fMask = SIF_ALL;
            SendMessageW(hwnd_, SBM_GETSCROLLINFO, 0,
                         reinterpret_cast<LPARAM>(&info));
            const int range =
                info.nMax - static_cast<int>(info.nPage) + 1 - info.nMin;
            const int percent =
                range <= 0 ? 0 : MulDiv(100, info.nPos - info.nMin, range);
            *value = SysAllocString(std::to_wstring(percent).c_str());
            return S_OK;
        }
        if (entry != nullptr && date_picker(*entry)) {
            wchar_t shown[128]{};  // the date as the control shows it
            GetWindowTextW(hwnd_, shown, 128);
            *value = SysAllocString(shown);
            return S_OK;
        }
        if (entry != nullptr && entry->kind == "MonthView") {
            *value = SysAllocString(selected_days().c_str());
            return S_OK;
        }
        return standard_->get_accValue(child, value);
    }
    STDMETHODIMP get_accDescription(const VARIANT child, BSTR* text) override {
        return drawn(child) != nullptr
                   ? nothing(text)
                   : standard_->get_accDescription(child, text);
    }
    STDMETHODIMP get_accRole(const VARIANT child, VARIANT* role) override {
        if (const auto* inside = drawn(child)) {
            return number(role, inside->kind == "Line" ? ROLE_SYSTEM_SEPARATOR
                                                       : ROLE_SYSTEM_GRAPHIC);
        }
        if (check_item(child)) {
            return number(role, ROLE_SYSTEM_CHECKBUTTON);
        }
        const auto* entry =
            child.vt == VT_I4 && child.lVal == CHILDID_SELF ? self() : nullptr;
        if (entry != nullptr && flat_bar(*entry)) {
            return number(role, ROLE_SYSTEM_SCROLLBAR);
        }
        if (entry != nullptr && date_picker(*entry)) {
            return number(role, ROLE_SYSTEM_COMBOBOX);
        }
        return standard_->get_accRole(child, role);
    }
    STDMETHODIMP get_accState(const VARIANT child, VARIANT* state) override {
        if (const auto* entry = drawn(child)) {
            return number(state, entry->enabled ? 0 : STATE_SYSTEM_UNAVAILABLE);
        }
        const HRESULT status = standard_->get_accState(child, state);
        if (SUCCEEDED(status) && state->vt == VT_I4 && check_item(child) &&
            checked(child.lVal - 1)) {
            state->lVal |= STATE_SYSTEM_CHECKED;
        }
        return status;
    }
    STDMETHODIMP get_accHelp(const VARIANT child, BSTR* help) override {
        return drawn(child) != nullptr ? nothing(help)
                                       : standard_->get_accHelp(child, help);
    }
    STDMETHODIMP get_accHelpTopic(BSTR* file, const VARIANT child,
                                  LONG* topic) override {
        return drawn(child) != nullptr
                   ? nothing(file)
                   : standard_->get_accHelpTopic(file, child, topic);
    }
    STDMETHODIMP get_accKeyboardShortcut(const VARIANT child,
                                         BSTR* key) override {
        return drawn(child) != nullptr
                   ? nothing(key)
                   : standard_->get_accKeyboardShortcut(child, key);
    }
    STDMETHODIMP get_accFocus(VARIANT* child) override {
        return standard_->get_accFocus(child);
    }
    STDMETHODIMP get_accSelection(VARIANT* children) override {
        return standard_->get_accSelection(children);
    }
    STDMETHODIMP get_accDefaultAction(const VARIANT child,
                                      BSTR* action) override {
        if (drawn(child) != nullptr) {
            return nothing(action);
        }
        if (check_item(child)) {
            *action = SysAllocString(checked(child.lVal - 1) ? L"Uncheck"  //
                                                             : L"Check");
            return S_OK;
        }
        return standard_->get_accDefaultAction(child, action);
    }
    STDMETHODIMP accSelect(const LONG flags, const VARIANT child) override {
        return drawn(child) != nullptr ? S_FALSE
                                       : standard_->accSelect(flags, child);
    }
    STDMETHODIMP accLocation(LONG* left, LONG* top, LONG* width, LONG* height,
                             const VARIANT child) override {
        if (const auto* entry = drawn(child)) {
            const RECT area = area_of(*entry);
            *left = area.left;
            *top = area.top;
            *width = area.right - area.left;
            *height = area.bottom - area.top;
            return S_OK;
        }
        return standard_->accLocation(left, top, width, height, child);
    }
    STDMETHODIMP accNavigate(const LONG direction, const VARIANT from,
                             VARIANT* to) override {
        if (drawn(from) == nullptr) {
            return standard_->accNavigate(direction, from, to);
        }
        to->vt = VT_EMPTY;
        const auto all = children();
        const auto at =
            std::find(all.begin(), all.end(), static_cast<WindowId>(from.lVal));
        if (direction == NAVDIR_NEXT && at + 1 != all.end()) {
            return number(to, static_cast<LONG>(*(at + 1)));
        }
        if (direction == NAVDIR_PREVIOUS && at != all.begin()) {
            return number(to, static_cast<LONG>(*(at - 1)));
        }
        return S_FALSE;
    }
    STDMETHODIMP accHitTest(const LONG x, const LONG y,
                            VARIANT* child) override {
        const HRESULT status = standard_->accHitTest(x, y, child);
        if (status != S_OK || child->vt != VT_I4 ||
            child->lVal != CHILDID_SELF) {
            return status;  // a control with a window is there, or nothing
        }
        for (const WindowId id : children()) {
            const RECT area = area_of(*host()->find(id));
            if (PtInRect(&area, POINT{x, y}) != FALSE) {
                child->lVal = static_cast<LONG>(id);  // the last is on top
            }
        }
        return S_OK;
    }
    STDMETHODIMP accDoDefaultAction(const VARIANT child) override {
        if (drawn(child) != nullptr) {
            return DISP_E_MEMBERNOTFOUND;
        }
        if (check_item(child)) {
            host()->queue(UiEvent{window_, "UserCheck", {child.lVal - 1L}});
            return S_OK;
        }
        return standard_->accDoDefaultAction(child);
    }
    STDMETHODIMP put_accName(const VARIANT child, BSTR name) override {
        return standard_->put_accName(child, name);
    }
    STDMETHODIMP put_accValue(const VARIANT child, BSTR value) override {
        return standard_->put_accValue(child, value);
    }

private:
    ~WindowAccess() {
        if (others_ != nullptr) {
            others_->Release();
        }
        standard_->Release();
    }

    [[nodiscard]] static bool flat_bar(const Win32Host::Entry& entry) {
        return entry.kind == "FlatHScrollBar" || entry.kind == "FlatVScrollBar";
    }

    [[nodiscard]] static bool date_picker(const Win32Host::Entry& entry) {
        return entry.kind.rfind("DTPicker", 0) == 0;
    }

    // The selected day of a calendar, or the first and the last one.
    [[nodiscard]] std::wstring selected_days() const {
        SYSTEMTIME days[2]{};
        if (SendMessageW(hwnd_, MCM_GETSELRANGE, 0,
                         reinterpret_cast<LPARAM>(days)) == 0) {
            if (SendMessageW(hwnd_, MCM_GETCURSEL, 0,
                             reinterpret_cast<LPARAM>(days)) == 0) {
                return {};
            }
            days[1] = days[0];
        }
        const auto text = [](const SYSTEMTIME& day) {
            wchar_t out[128]{};
            GetDateFormatW(LOCALE_USER_DEFAULT, DATE_LONGDATE, &day, nullptr,
                           out, 128);
            return std::wstring(out);
        };
        const std::wstring first = text(days[0]);
        const std::wstring last = text(days[1]);
        return first == last ? first : first + L" - " + last;
    }

    // The visible controls without a window that are drawn in one.
    [[nodiscard]] static std::vector<WindowId> drawn_in(const Win32Host& host,
                                                        const WindowId window) {
        std::vector<WindowId> found;
        for (const auto& [id, entry] : host.windows_) {
            if (entry->parent == window && is_drawn(*entry)) {
                found.push_back(id);
            }
        }
        return found;
    }
    [[nodiscard]] static bool is_drawn(const Win32Host::Entry& entry) {
        return entry.lightweight && entry.visible &&
               (entry.kind == "Image" || entry.kind == "Shape" ||
                entry.kind == "Line");
    }

    // The object may outlive the window and the host.
    [[nodiscard]] Win32Host* host() const { return *host_; }
    [[nodiscard]] const Win32Host::Entry* self() const {
        return host() != nullptr ? host()->find(window_) : nullptr;
    }
    [[nodiscard]] std::vector<WindowId> children() const {
        return host() != nullptr ? drawn_in(*host(), window_)
                                 : std::vector<WindowId>{};
    }
    [[nodiscard]] const Win32Host::Entry* drawn(const VARIANT& child) const {
        if (child.vt != VT_I4 || child.lVal <= 0 || host() == nullptr) {
            return nullptr;
        }
        const auto* entry = host()->find(static_cast<WindowId>(child.lVal));
        return entry != nullptr && entry->parent == window_ && is_drawn(*entry)
                   ? entry
                   : nullptr;
    }
    [[nodiscard]] bool check_item(const VARIANT& child) const {
        const auto* entry = self();
        return entry != nullptr && entry->check_list && child.vt == VT_I4 &&
               child.lVal > 0;
    }
    [[nodiscard]] bool checked(const LONG index) const {
        const auto* entry = self();
        return entry != nullptr &&
               static_cast<std::size_t>(index) < entry->checks.size() &&
               entry->checks[static_cast<std::size_t>(index)];
    }

    // A drawn control's place on the screen, in pixels.
    [[nodiscard]] RECT area_of(const Win32Host::Entry& entry) const {
        const Win32Host& host = **host_;
        const auto pixels = [](const double twips, const long dpi) {
            return static_cast<LONG>(
                std::lround(twips * static_cast<double>(dpi) / 1440.0));
        };
        const Rect& at = entry.bounds;
        RECT area{pixels(at.left, host.dpi_x_), pixels(at.top, host.dpi_y_),
                  pixels(at.left + at.width, host.dpi_x_),
                  pixels(at.top + at.height, host.dpi_y_)};
        if (const auto* owner = self(); owner != nullptr && owner->is_form) {
            OffsetRect(&area, owner->off_x, owner->off_y);
        }
        MapWindowPoints(hwnd_, nullptr, reinterpret_cast<POINT*>(&area), 2);
        return area;
    }

    static HRESULT nothing(BSTR* text) {
        *text = nullptr;
        return S_FALSE;
    }
    static HRESULT number(VARIANT* out, const LONG value) {
        out->vt = VT_I4;
        out->lVal = value;
        return S_OK;
    }

    LONG references_{1};
    std::shared_ptr<Win32Host*> host_;
    WindowId window_;
    HWND hwnd_;
    IAccessible* standard_;
    IEnumVARIANT* others_{nullptr};
    std::size_t next_{0};
};

void Win32Host::name_by_tip(Entry& entry) {
    const bool captionless =
        entry.kind == "CommandButton" || entry.kind == "CheckBox" ||
        entry.kind == "OptionButton" || entry.kind == "PictureBox";
    const std::string& name =
        captionless && entry.caption.empty() ? entry.tip : entry.caption;
    const bool needed = captionless && entry.caption.empty() && !name.empty();
    if (needed || entry.named_by_tip) {
        annotate(entry.hwnd, needed ? widen(name) : std::wstring{}, 0);
        entry.named_by_tip = needed;
    }
}

std::intptr_t Win32Host::answer_accessibility(HWND__* hwnd,
                                              const std::uintptr_t wparam,
                                              const std::intptr_t lparam) {
    auto* entry = find(Win32Support::id_of(hwnd));
    if (entry == nullptr) {
        return 0;
    }
    if (!ole_ready_) {
        ole_ready_ = SUCCEEDED(OleInitialize(nullptr));
    }
    if (!entry->asked) {
        entry->asked = true;
        name_by_tip(*entry);
    }
    const AccessLibrary& library = AccessLibrary::get();
    // (The upper half of the parameter may or may not repeat the sign.)
    if (static_cast<LONG>(lparam) != static_cast<LONG>(OBJID_CLIENT) ||
        library.create == nullptr || library.answer == nullptr ||
        !WindowAccess::wanted(*this, *entry)) {
        return 0;
    }
    IAccessible* standard = nullptr;
    if (FAILED(library.create(hwnd, OBJID_CLIENT, kAccessibleId,
                              reinterpret_cast<void**>(&standard))) ||
        standard == nullptr) {
        return 0;
    }
    if (access_host_ == nullptr) {
        access_host_ = std::make_shared<Win32Host*>(this);
    }
    auto* object = new WindowAccess(access_host_, entry->id, hwnd, standard);
    const LRESULT answer = library.answer(kAccessibleId, wparam,
                                          static_cast<IAccessible*>(object));
    object->Release();
    return answer;
}
