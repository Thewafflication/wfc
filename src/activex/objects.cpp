#if defined(_WIN32) && !defined(__WINE__)

#define NOMINMAX
#include <windows.h>
// The order matters: windows.h comes first.
#include "objects.hpp"

#include <algorithm>
#include <cstring>
#include <deque>
#include <new>

#include "../interpreter/interpreter.hpp"
#include "control.hpp"
#include "marshal.hpp"

namespace wfc::activex {

namespace {

using wfc::compiler::LibraryArgument;
using wfc::compiler::LibraryFailure;
using wfc::compiler::LibraryObject;
using wfc::detail::ProgramScope;
using wfc::detail::Value;

// No C++ exception leaves a COM method.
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

// The HRESULT of a Visual Basic error number (measured with VB6).
[[nodiscard]] HRESULT result_of(const std::int32_t number) {
    if (number < 0) {
        return number;
    }
    const auto code =
        static_cast<std::uint32_t>(number == 0 || number > 0xFFFF ? 5 : number);
    return static_cast<HRESULT>(0x800A0000U | code);
}

// `For Each` over an object of the program: the items it has now.
class Items final : public IEnumVARIANT {
public:
    explicit Items(Server& server) : server_(server) { server_.use(); }

    [[nodiscard]] HRESULT fill(const std::vector<Value>& values) {
        ComType variant;
        items_.resize(values.size());
        for (std::size_t i = 0; i < values.size(); ++i) {
            VariantInit(&items_[i]);
            if (const HRESULT result =
                    write_value(variant, values[i], &items_[i], false);
                FAILED(result)) {
                return result;
            }
        }
        return S_OK;
    }

    STDMETHODIMP QueryInterface(REFIID wanted, void** result) override {
        if (result == nullptr) {
            return E_POINTER;
        }
        *result = nullptr;
        if (wanted != IID_IUnknown && wanted != IID_IEnumVARIANT) {
            return E_NOINTERFACE;
        }
        *result = static_cast<IEnumVARIANT*>(this);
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
    STDMETHODIMP Next(const ULONG wanted, VARIANT* const into,
                      ULONG* const given) override {
        ULONG count = 0;
        while (count < wanted && at_ < items_.size()) {
            VariantInit(into + count);
            if (const HRESULT result = VariantCopy(into + count, &items_[at_]);
                FAILED(result)) {
                return result;
            }
            ++count;
            ++at_;
        }
        if (given != nullptr) {
            *given = count;
        }
        return count == wanted ? S_OK : S_FALSE;
    }
    STDMETHODIMP Skip(const ULONG count) override {
        const std::size_t left = items_.size() - at_;
        at_ += std::min<std::size_t>(count, left);
        return count <= left ? S_OK : S_FALSE;
    }
    STDMETHODIMP Reset() override {
        at_ = 0;
        return S_OK;
    }
    STDMETHODIMP Clone(IEnumVARIANT** const result) override {
        return guarded([&]() -> HRESULT {
            auto* const copy = new Items(server_);
            copy->items_.resize(items_.size());
            for (std::size_t i = 0; i < items_.size(); ++i) {
                VariantInit(&copy->items_[i]);
                VariantCopy(&copy->items_[i], &items_[i]);
            }
            copy->at_ = at_;
            *result = copy;
            return S_OK;
        });
    }

private:
    ~Items() {
        for (auto& item : items_) {
            VariantClear(&item);
        }
        server_.leave();
    }

    Server& server_;
    std::vector<VARIANT> items_;
    std::size_t at_{};
    ULONG references_{1};
};

// The enumerator of an object that lists its items (a Collection); null with
// S_FALSE when it lists none.
[[nodiscard]] HRESULT items_of(Server& server, const LibraryObject object,
                               IUnknown*& made) {
    made = nullptr;
    std::vector<LibraryArgument> none;
    Value listed{wfc::detail::Empty{}};
    LibraryFailure failure;
    if (object == nullptr || !server.program().call(object, "call:wfcitems",
                                                    none, listed, failure)) {
        return S_FALSE;
    }
    if (failure.number != 0) {
        return report(failure);
    }
    const auto* const array = std::get_if<wfc::detail::ArrayValue>(&listed);
    auto* const items = new Items(server);
    const HRESULT result =
        items->fill(array != nullptr ? array->elements : std::vector<Value>{});
    if (FAILED(result)) {
        items->Release();
        return result;
    }
    made = items;
    return S_OK;
}

// The list of the event source of an object. (A control has one more point,
// for its properties; like Visual Basic it does not list that one.)
class Points final : public IEnumConnectionPoints {
public:
    explicit Points(std::vector<ComPointer<IConnectionPoint>> items,
                    const std::size_t at = 0)
        : items_(std::move(items)), at_(at) {}
    Points(const Points&) = delete;
    Points& operator=(const Points&) = delete;

    STDMETHODIMP QueryInterface(REFIID wanted, void** result) override {
        if (result == nullptr) {
            return E_POINTER;
        }
        *result = nullptr;
        if (wanted != IID_IUnknown && wanted != IID_IEnumConnectionPoints) {
            return E_NOINTERFACE;
        }
        *result = static_cast<IEnumConnectionPoints*>(this);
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
    STDMETHODIMP Next(const ULONG wanted, IConnectionPoint** const into,
                      ULONG* const given) override {
        if (into == nullptr || (given == nullptr && wanted != 1U)) {
            return E_POINTER;
        }
        ULONG count = 0;
        while (count < wanted && at_ < items_.size()) {
            into[count] = items_[at_++].get();
            into[count++]->AddRef();
        }
        if (given != nullptr) {
            *given = count;
        }
        return count == wanted ? S_OK : S_FALSE;
    }
    STDMETHODIMP Skip(const ULONG count) override {
        const std::size_t left = items_.size() - at_;
        at_ += std::min<std::size_t>(count, left);
        return count <= left ? S_OK : S_FALSE;
    }
    STDMETHODIMP Reset() override {
        at_ = 0;
        return S_OK;
    }
    STDMETHODIMP Clone(IEnumConnectionPoints** const result) override {
        if (result == nullptr) {
            return E_POINTER;
        }
        *result = nullptr;
        return guarded([&]() -> HRESULT {
            *result = new Points(items_, at_);
            return S_OK;
        });
    }

private:
    ~Points() = default;

    std::vector<ComPointer<IConnectionPoint>> items_;
    std::size_t at_;
    ULONG references_{1};
};

class Object;

// One interface of an object: what a client's pointer points to. Its first
// member is the vtable pointer, as COM wants it.
struct Face final {
    const void* const* vtable{};
    Object* owner{};
    const ComInterface* type{};
    std::string prefix;  // of an implemented interface: "ishape_"
};

// The event source of an object.
class EventPoint final : public IConnectionPoint {
public:
    explicit EventPoint(Object& owner) : owner_(owner) {}
    ~EventPoint() {
        for (const auto& [cookie, sink] : sinks_) {
            sink->Release();
        }
    }
    EventPoint(const EventPoint&) = delete;
    EventPoint& operator=(const EventPoint&) = delete;

    STDMETHODIMP QueryInterface(REFIID wanted, void** result) override;
    STDMETHODIMP_(ULONG) AddRef() override;
    STDMETHODIMP_(ULONG) Release() override;
    STDMETHODIMP GetConnectionInterface(IID* result) override;
    STDMETHODIMP GetConnectionPointContainer(
        IConnectionPointContainer** result) override;
    STDMETHODIMP Advise(IUnknown* sink, DWORD* cookie) override;
    STDMETHODIMP Unadvise(DWORD cookie) override;
    STDMETHODIMP EnumConnections(IEnumConnections** result) override {
        if (result == nullptr) {
            return E_POINTER;
        }
        *result = nullptr;
        return E_NOTIMPL;
    }

    [[nodiscard]] std::vector<ComPointer<IDispatch>> sinks() const {
        std::vector<ComPointer<IDispatch>> list;
        for (const auto& [cookie, sink] : sinks_) {
            sink->AddRef();
            list.emplace_back(sink);
        }
        return list;
    }

private:
    Object& owner_;
    std::map<DWORD, IDispatch*> sinks_;
    DWORD next_{1};
};

// An object of a public class: its dual interface, the interfaces it
// implements, its type information and its events.
class Object final : public Exported,
                     public IProvideClassInfo2,
                     public ISupportErrorInfo,
                     public IConnectionPointContainer,
                     public ServedIdentity {
public:
    Object(Server& server, const ComClass& type, const LibraryObject held)
        : Exported(server, held), type_(type), events_(*this) {
        add_face(*type.face, {});
        for (const auto* const item : type.implemented) {
            add_face(*item, item->name + "_");
        }
        if (auto control =
                type.is_control ? server.program().control_of(held) : nullptr) {
            control_ = std::make_unique<ControlPart>(
                server, type, std::move(control),
                static_cast<IConnectionPointContainer&>(*this));
        }
    }

    [[nodiscard]] ControlPart* control() override { return control_.get(); }

    [[nodiscard]] IDispatch* dispatch() override {
        return reinterpret_cast<IDispatch*>(&faces_.front());
    }
    [[nodiscard]] const ComClass& type() const { return type_; }
    [[nodiscard]] Server& its_server() const { return server(); }

    [[nodiscard]] HRESULT query(REFIID wanted, void** result);
    [[nodiscard]] HRESULT call(const Face& face, std::uint32_t member,
                               ArgumentReader& arguments);
    [[nodiscard]] HRESULT invoke(Face& face, DISPID id, WORD flags,
                                 DISPPARAMS* arguments, VARIANT* result,
                                 EXCEPINFO* exception, UINT* bad_argument);
    void raise(const std::string& name, std::vector<Value>& arguments) override;

    STDMETHODIMP QueryInterface(REFIID wanted, void** result) override {
        return query(wanted, result);
    }
    STDMETHODIMP_(ULONG) AddRef() override { return ++references_; }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG left = --references_;
        if (left == 0U) {
            references_ = 1000000U;  // Class_Terminate may pass the object on
            delete this;
        }
        return left;
    }
    STDMETHODIMP GetClassInfo(ITypeInfo** const result) override {
        if (result == nullptr) {
            return E_POINTER;
        }
        *result = type_.info.get();
        (*result)->AddRef();
        return S_OK;
    }
    STDMETHODIMP GetGUID(const DWORD kind, GUID* const result) override {
        if (result == nullptr) {
            return E_POINTER;
        }
        *result = IID_NULL;
        if (kind != GUIDKIND_DEFAULT_SOURCE_DISP_IID) {
            return E_INVALIDARG;
        }
        if (!type_.events_info) {
            return E_FAIL;
        }
        *result = type_.events_iid;
        return S_OK;
    }
    STDMETHODIMP InterfaceSupportsErrorInfo(REFIID asked) override {
        return std::any_of(faces_.begin(), faces_.end(),
                           [&](const Face& face) {
                               return face.type->answers_to(asked);
                           }) ||
                       asked == IID_IDispatch
                   ? S_OK
                   : S_FALSE;
    }
    STDMETHODIMP EnumConnectionPoints(
        IEnumConnectionPoints** const result) override {
        if (result == nullptr) {
            return E_POINTER;
        }
        *result = nullptr;
        return guarded([&]() -> HRESULT {
            std::vector<ComPointer<IConnectionPoint>> items;
            if (type_.events_info) {
                AddRef();
                items.emplace_back(static_cast<IConnectionPoint*>(&events_));
            }
            *result = new Points(std::move(items));
            return S_OK;
        });
    }
    STDMETHODIMP FindConnectionPoint(REFIID wanted,
                                     IConnectionPoint** const result) override {
        if (result == nullptr) {
            return E_POINTER;
        }
        *result = nullptr;
        if (control_ != nullptr && wanted == IID_IPropertyNotifySink) {
            *result = &control_->notifies();
            AddRef();
            return S_OK;
        }
        if (!type_.events_info || wanted != type_.events_iid) {
            return E_NOINTERFACE;  // what Visual Basic's objects say
        }
        *result = &events_;
        AddRef();
        return S_OK;
    }
    const void* STDMETHODCALLTYPE program() override {
        return &server().program().context();
    }
    void* STDMETHODCALLTYPE object() override { return Exported::object(); }

private:
    ~Object() override = default;

    void add_face(const ComInterface& type, std::string prefix) {
        faces_.push_back(
            Face{type.vtable.data(), this, &type, std::move(prefix)});
    }

    const ComClass& type_;
    std::deque<Face> faces_;  // their addresses stay
    EventPoint events_;
    std::unique_ptr<ControlPart> control_;  // for a UserControl
    ULONG references_{1};
};

HRESULT Object::query(REFIID wanted, void** const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = nullptr;
    if (wanted == IID_IUnknown || wanted == IID_IDispatch) {
        *result = &faces_.front();
    } else if (wanted == IID_IProvideClassInfo ||
               wanted == IID_IProvideClassInfo2) {
        *result = static_cast<IProvideClassInfo2*>(this);
    } else if (wanted == IID_ISupportErrorInfo) {
        *result = static_cast<ISupportErrorInfo*>(this);
    } else if (wanted == IID_IConnectionPointContainer) {
        *result = static_cast<IConnectionPointContainer*>(this);
    } else if (wanted == kServedObject) {
        *result = static_cast<ServedIdentity*>(this);
    } else {
        for (auto& face : faces_) {
            if (face.type->answers_to(wanted)) {
                *result = &face;
                break;
            }
        }
        if (*result == nullptr && control_ != nullptr) {
            *result = control_->find(wanted);
        }
    }
    if (*result == nullptr) {
        return E_NOINTERFACE;
    }
    AddRef();
    return S_OK;
}

// Keeps an object through a call that may let go of it.
class Hold final {
public:
    explicit Hold(Object& object) : object_(object) { object_.AddRef(); }
    ~Hold() { object_.Release(); }
    Hold(const Hold&) = delete;
    Hold& operator=(const Hold&) = delete;

private:
    Object& object_;
};

// Runs the member of the program with the arguments as COM passed them.
HRESULT Object::call(const Face& face, const std::uint32_t index,
                     ArgumentReader& reader) {
    if (!server().on_its_thread()) {
        return RPC_E_WRONG_THREAD;
    }
    const Hold hold(*this);
    const ProgramScope scope(&server().program().context());
    const ComMember& member = face.type->members[index];
    std::vector<LibraryArgument> arguments;
    std::vector<void*> places;
    for (const auto& parameter : member.parameters) {
        const void* at = nullptr;
        if (parameter.by_address) {
            at = *static_cast<void* const*>(reader.next(sizeof(void*), false));
        } else if (parameter.type.type == VT_VARIANT &&
                   !parameter.type.is_array) {
            at = reader.whole(sizeof(VARIANT));
        } else {
            at = reader.next(parameter.type.size(), parameter.type.is_float());
        }
        LibraryArgument argument;
        if (at == nullptr) {
            argument.value = Value{wfc::detail::Empty{}};
            argument.omitted = true;
        } else {
            argument.value = read_value(parameter.type, at, argument.omitted);
        }
        places.push_back(parameter.written ? const_cast<void*>(at) : nullptr);
        arguments.push_back(std::move(argument));
    }
    if (member.takes_rest && !arguments.empty()) {
        // A ParamArray: the program takes its elements one by one.
        const Value rest = std::move(arguments.back().value);
        arguments.pop_back();
        places.pop_back();
        if (const auto* const array =
                std::get_if<wfc::detail::ArrayValue>(&rest)) {
            for (const auto& item : array->elements) {
                arguments.push_back(LibraryArgument{item, false, false});
            }
        }
        places.resize(arguments.size(), nullptr);
    }
    void* into = nullptr;
    if (member.has_result) {
        into = *static_cast<void* const*>(reader.next(sizeof(void*), false));
        if (into == nullptr) {
            return E_POINTER;
        }
        std::memset(into, 0, member.result.size());
    }
    Value result{wfc::detail::Empty{}};
    LibraryFailure failure;
    if (!server().program().call(Exported::object(), member.key(face.prefix),
                                 arguments, result, failure)) {
        return E_NOTIMPL;
    }
    if (failure.number != 0) {
        return report(failure);
    }
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        if (places[i] == nullptr || !arguments[i].stored) {
            continue;
        }
        if (const HRESULT written = write_value(
                member.parameters[i].type, arguments[i].value, places[i], true);
            FAILED(written)) {
            return written;
        }
    }
    if (into == nullptr) {
        return S_OK;
    }
    if (member.result.type == VT_UNKNOWN && !member.result.is_array) {
        // `NewEnum`: what For Each of the caller walks through.
        IUnknown* items = nullptr;
        const HRESULT made =
            items_of(server(), server().program().unwrap(result), items);
        if (made != S_FALSE) {
            *static_cast<IUnknown**>(into) = items;
            return made;
        }
    }
    return write_value(member.result, result, into, false);
}

// The arguments of a late-bound call, made to fit: ITypeInfo::Invoke takes a
// variable for a ByRef parameter only when it is of the very type, where
// Visual Basic converts it, there and back; and it wants a value for an
// optional argument that has a type but no default.
class FittedArguments final {
public:
    FittedArguments(const ComMember* const member, DISPPARAMS& given)
        : given_(given), fitted_(given) {
        if (member == nullptr || member->takes_rest) {
            return;
        }
        if (!place(*member)) {
            // ITypeInfo::Invoke reports what is wrong, but for a record that
            // is left out.
            for (std::size_t i = 0; i < placed_.size(); ++i) {
                if (placed_[i] == nullptr && given_.cArgs < placed_.size() &&
                    is_record(member->parameters[i])) {
                    problem_ = DISP_E_PARAMNOTOPTIONAL;
                }
            }
            return;
        }
        const std::size_t count = member->parameters.size();
        arguments_.resize(count);
        kept_.resize(count);
        for (std::size_t i = 0; i < count; ++i) {
            // The last argument comes first.
            fit(member->parameters[i], i, arguments_[count - 1U - i]);
        }
        fitted_.rgvarg = arguments_.data();
        fitted_.cArgs = static_cast<UINT>(count);
        fitted_.cNamedArgs = puts_ ? 1U : 0U;
        fitted_.rgdispidNamedArgs = puts_ ? &put_ : nullptr;
    }
    ~FittedArguments() {
        for (auto& item : kept_) {
            if (item.used) {
                VariantClear(&item.value);
            }
        }
    }
    FittedArguments(const FittedArguments&) = delete;
    FittedArguments& operator=(const FittedArguments&) = delete;

    [[nodiscard]] DISPPARAMS* get() { return &fitted_; }
    // Why the call cannot be made; S_OK when ITypeInfo::Invoke decides.
    [[nodiscard]] HRESULT problem() const { return problem_; }

    // After the call: the caller's variables get the new values.
    void give_back() {
        for (std::size_t i = 0; i < kept_.size(); ++i) {
            if (kept_[i].used && placed_[i] != nullptr &&
                (placed_[i]->vt & VT_BYREF) != 0) {
                bool omitted = false;
                static_cast<void>(write_through(
                    *placed_[i],
                    read_value(ComType{}, &kept_[i].value, omitted)));
            }
        }
    }

private:
    struct Kept final {
        VARIANT value{};
        bool used{};
    };

    [[nodiscard]] static bool is_record(const ComParameter& parameter) {
        return parameter.type.type == VT_RECORD && !parameter.type.is_array;
    }

    // Which argument belongs to which parameter; false when the call does not
    // fit the member.
    [[nodiscard]] bool place(const ComMember& member) {
        const std::size_t count = member.parameters.size();
        placed_.assign(count, nullptr);
        const UINT named = given_.cNamedArgs;
        if (given_.cArgs > count || named > given_.cArgs) {
            return false;
        }
        for (UINT i = 0; i < given_.cArgs; ++i) {
            std::size_t at = given_.cArgs - 1U - i;
            if (i < named) {
                const DISPID id = given_.rgdispidNamedArgs[i];
                puts_ = puts_ || id == DISPID_PROPERTYPUT;
                at = id == DISPID_PROPERTYPUT ? count - 1U
                                              : static_cast<std::size_t>(id);
            }
            if (at >= count || placed_[at] != nullptr) {
                return false;
            }
            placed_[at] = &given_.rgvarg[i];
        }
        for (std::size_t i = 0; i < count; ++i) {
            if (placed_[i] == nullptr && !member.parameters[i].is_optional) {
                return false;
            }
        }
        return true;
    }

    void fit(const ComParameter& parameter, const std::size_t i,
             VARIANT& argument) {
        const VARTYPE wanted = parameter.type.type;
        const bool plain = !parameter.type.is_array && wanted != VT_VARIANT;
        if (placed_[i] != nullptr && is_record(parameter)) {
            argument = *placed_[i];
            fit_record(*parameter.type.record, i, argument);
            return;
        }
        if (placed_[i] == nullptr ||
            (placed_[i]->vt == VT_ERROR &&
             placed_[i]->scode == DISP_E_PARAMNOTFOUND)) {
            VariantInit(&argument);
            if (plain && parameter.is_optional && !parameter.has_default) {
                // 0, "" or Nothing.
                VariantInit(&kept_[i].value);
                kept_[i].value.vt = wanted;
                kept_[i].used = true;
                point(parameter, kept_[i].value, argument);
                return;
            }
            argument.vt = VT_ERROR;
            argument.scode = DISP_E_PARAMNOTFOUND;
            return;
        }
        argument = *placed_[i];  // still the caller's
        if (!parameter.by_address || !parameter.written || !plain ||
            argument.vt == (VT_BYREF | wanted)) {
            return;
        }
        auto& value = kept_[i].value;
        VariantInit(&value);
        if (FAILED(VariantCopyInd(&value, &argument))) {
            return;
        }
        if (value.vt == VT_ERROR ||
            FAILED(VariantChangeType(&value, &value, 0, wanted))) {
            VariantClear(&value);
            return;
        }
        kept_[i].used = true;
        point(parameter, value, argument);
    }

    // A record goes by its address: the caller's own when it is ByRef, else
    // that of a copy. Nothing but a record of the type will do.
    void fit_record(const ComRecord& record, const std::size_t i,
                    VARIANT& argument) {
        if (argument.vt == (VT_BYREF | VT_RECORD)) {
            if (argument.pRecInfo == nullptr ||
                record.info->IsMatchingType(argument.pRecInfo) == FALSE) {
                problem_ = DISP_E_TYPEMISMATCH;
            }
            return;
        }
        auto& value = kept_[i].value;
        VariantInit(&value);
        if (FAILED(VariantCopyInd(&value, &argument)) ||
            value.vt != VT_RECORD || value.pRecInfo == nullptr ||
            record.info->IsMatchingType(value.pRecInfo) == FALSE) {
            VariantClear(&value);
            problem_ = DISP_E_TYPEMISMATCH;
            return;
        }
        kept_[i].used = true;
        argument = value;
        argument.vt = VT_BYREF | VT_RECORD;
    }

    static void point(const ComParameter& parameter, VARIANT& value,
                      VARIANT& argument) {
        if (!parameter.by_address) {
            argument = value;
            return;
        }
        argument.vt = static_cast<VARTYPE>(VT_BYREF | value.vt);
        argument.byref = &value.llVal;
    }

    DISPPARAMS& given_;
    std::vector<const VARIANT*> placed_;  // by parameter; null: left out
    std::vector<VARIANT> arguments_;      // not owned
    std::vector<Kept> kept_;
    DISPID put_{DISPID_PROPERTYPUT};
    bool puts_{};
    HRESULT problem_{S_OK};
    DISPPARAMS fitted_;
};

HRESULT Object::invoke(Face& face, const DISPID id, const WORD flags,
                       DISPPARAMS* const arguments, VARIANT* const result,
                       EXCEPINFO* const exception, UINT* const bad_argument) {
    if (!server().on_its_thread()) {
        return RPC_E_WRONG_THREAD;
    }
    if (arguments == nullptr) {
        return E_POINTER;
    }
    const Hold hold(*this);
    const ComMember* wanted = nullptr;
    for (const auto& member : face.type->members) {
        if (member.id == id && (member.kind & flags) != 0) {
            wanted = &member;
            break;
        }
    }
    FittedArguments fitted(wanted, *arguments);
    if (FAILED(fitted.problem())) {
        return fitted.problem();
    }
    SetErrorInfo(0, nullptr);
    const HRESULT done = face.type->info->Invoke(
        &face, id, flags, fitted.get(), result, exception, bad_argument);
    if (SUCCEEDED(done)) {
        const ProgramScope scope(&server().program().context());
        fitted.give_back();
    }
    return done;
}

void Object::raise(const std::string& name, std::vector<Value>& arguments) {
    const ComMember* event = nullptr;
    for (const auto& item : type_.events) {
        if (item.name == lower(name)) {
            event = &item;
        }
    }
    const auto sinks = events_.sinks();
    if (event == nullptr || sinks.empty()) {
        return;
    }
    const Hold hold(*this);
    const std::size_t count =
        std::min(arguments.size(), event->parameters.size());
    for (const auto& sink : sinks) {
        // The last argument comes first. A ByRef one points to `held`.
        struct Held final {
            VARIANT value{};
        };
        std::vector<Held> held(count);
        std::vector<VARIANT> given(count);
        bool good = true;
        for (std::size_t i = 0; i < count; ++i) {
            const auto& parameter = event->parameters[i];
            VARIANT& value = held[i].value;
            VARIANT& argument = given[count - 1U - i];
            VariantInit(&value);
            VariantInit(&argument);
            const VARTYPE type = static_cast<VARTYPE>(
                parameter.type.type | (parameter.type.is_array ? VT_ARRAY : 0));
            const bool is_variant = type == VT_VARIANT;
            if (type == VT_RECORD) {
                good = good && SUCCEEDED(write_record(*parameter.type.record,
                                                      arguments[i], value));
                if (!good) {
                    break;
                }
                argument = value;
                argument.vt = VT_BYREF | VT_RECORD;
                continue;
            }
            good = good &&
                   SUCCEEDED(write_value(
                       parameter.type, arguments[i],
                       is_variant ? static_cast<void*>(&value) : &value.llVal,
                       false));
            if (!good) {
                break;
            }
            if (!is_variant) {
                value.vt = type;
            }
            if (parameter.by_address) {
                argument.vt = static_cast<VARTYPE>(VT_BYREF | type);
                argument.byref =
                    is_variant ? static_cast<void*>(&value) : &value.llVal;
            } else {
                argument = value;
            }
        }
        if (good) {
            DISPPARAMS parameters{given.data(), nullptr,
                                  static_cast<UINT>(count), 0};
            static_cast<void>(sink->Invoke(
                event->id, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_METHOD,
                &parameters, nullptr, nullptr, nullptr));
            for (std::size_t i = 0; i < count; ++i) {
                if (event->parameters[i].by_address) {
                    bool omitted = false;
                    arguments[i] =
                        read_value(ComType{}, &held[i].value, omitted);
                }
            }
        }
        for (auto& item : held) {
            VariantClear(&item.value);
        }
    }
}

STDMETHODIMP EventPoint::QueryInterface(REFIID wanted, void** const result) {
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

STDMETHODIMP_(ULONG) EventPoint::AddRef() {
    return owner_.AddRef();
}

STDMETHODIMP_(ULONG) EventPoint::Release() {
    return owner_.Release();
}

STDMETHODIMP EventPoint::GetConnectionInterface(IID* const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = owner_.type().events_iid;
    return S_OK;
}

STDMETHODIMP EventPoint::GetConnectionPointContainer(
    IConnectionPointContainer** const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = &owner_;
    owner_.AddRef();
    return S_OK;
}

STDMETHODIMP EventPoint::Advise(IUnknown* const sink, DWORD* const cookie) {
    if (sink == nullptr || cookie == nullptr) {
        return E_POINTER;
    }
    *cookie = 0;
    IDispatch* handler = nullptr;
    if (FAILED(sink->QueryInterface(owner_.type().events_iid,
                                    reinterpret_cast<void**>(&handler))) &&
        FAILED(sink->QueryInterface(IID_IDispatch,
                                    reinterpret_cast<void**>(&handler)))) {
        return CONNECT_E_CANNOTCONNECT;
    }
    return guarded([&]() -> HRESULT {
        sinks_.emplace(next_, handler);
        *cookie = next_++;
        return S_OK;
    });
}

STDMETHODIMP EventPoint::Unadvise(const DWORD cookie) {
    const auto found = sinks_.find(cookie);
    if (found == sinks_.end()) {
        return CONNECT_E_NOCONNECTION;
    }
    IDispatch* const sink = found->second;
    sinks_.erase(found);
    sink->Release();
    return S_OK;
}

// An object without a public class (a private class, a Collection): other
// programs reach its public members by name.
class NamedObject final : public Exported,
                          public IDispatch,
                          public ServedIdentity {
public:
    NamedObject(Server& server, const LibraryObject held)
        : Exported(server, held), keys_(server.program().members(held)) {
        for (const auto& key : keys_) {
            const auto name = key.substr(key.find(':') + 1U);
            if (key.rfind("implements:", 0) != 0 && key != "new:" &&
                name != "_default" &&
                std::find(names_.begin(), names_.end(), name) == names_.end()) {
                names_.push_back(name);
            }
        }
    }

    [[nodiscard]] IDispatch* dispatch() override { return this; }

    STDMETHODIMP QueryInterface(REFIID wanted, void** const result) override {
        if (result == nullptr) {
            return E_POINTER;
        }
        *result = nullptr;
        if (wanted == IID_IUnknown || wanted == IID_IDispatch) {
            *result = static_cast<IDispatch*>(this);
        } else if (wanted == kServedObject) {
            *result = static_cast<ServedIdentity*>(this);
        } else {
            return E_NOINTERFACE;
        }
        AddRef();
        return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return ++references_; }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG left = --references_;
        if (left == 0U) {
            references_ = 1000000U;
            delete this;
        }
        return left;
    }
    STDMETHODIMP GetTypeInfoCount(UINT* const count) override {
        if (count == nullptr) {
            return E_POINTER;
        }
        *count = 0;
        return S_OK;
    }
    STDMETHODIMP GetTypeInfo(UINT, LCID, ITypeInfo** const result) override {
        if (result != nullptr) {
            *result = nullptr;
        }
        return E_NOTIMPL;
    }
    STDMETHODIMP GetIDsOfNames(REFIID, LPOLESTR* const names, const UINT count,
                               LCID, DISPID* const ids) override {
        if (names == nullptr || ids == nullptr || count == 0U) {
            return E_POINTER;
        }
        return guarded([&]() -> HRESULT {
            std::fill_n(ids, count, DISPID_UNKNOWN);
            const auto name = lower(narrow(names[0]));
            if (name == "_newenum") {
                ids[0] = DISPID_NEWENUM;
            } else {
                const auto found =
                    std::find(names_.begin(), names_.end(), name);
                if (found == names_.end()) {
                    return DISP_E_UNKNOWNNAME;
                }
                ids[0] = static_cast<DISPID>(found - names_.begin()) + 1;
            }
            return count == 1U ? S_OK : DISP_E_UNKNOWNNAME;
        });
    }
    STDMETHODIMP Invoke(const DISPID id, REFIID, LCID, const WORD flags,
                        DISPPARAMS* const given, VARIANT* const result,
                        EXCEPINFO* const exception, UINT*) override {
        if (!server().on_its_thread()) {
            return RPC_E_WRONG_THREAD;
        }
        if (given == nullptr) {
            return E_POINTER;
        }
        return guarded(
            [&] { return run(id, flags, *given, result, exception); });
    }
    const void* STDMETHODCALLTYPE program() override {
        return &server().program().context();
    }
    void* STDMETHODCALLTYPE object() override { return Exported::object(); }

private:
    ~NamedObject() override = default;

    [[nodiscard]] HRESULT run(const DISPID id, const WORD flags,
                              const DISPPARAMS& given, VARIANT* const result,
                              EXCEPINFO* const exception) {
        const ComPointer<IDispatch> hold = [this] {
            AddRef();
            return ComPointer<IDispatch>(this);
        }();
        const ProgramScope scope(&server().program().context());
        if (id == DISPID_NEWENUM) {
            IUnknown* items = nullptr;
            const HRESULT made = items_of(server(), Exported::object(), items);
            if (made != S_OK || result == nullptr) {
                if (items != nullptr) {
                    items->Release();
                }
                return made == S_FALSE ? DISP_E_MEMBERNOTFOUND : made;
            }
            VariantInit(result);
            result->vt = VT_UNKNOWN;
            result->punkVal = items;
            return S_OK;
        }
        std::string name = "_default";
        if (id != DISPID_VALUE) {
            if (id < 1 || static_cast<std::size_t>(id) > names_.size()) {
                return DISP_E_MEMBERNOTFOUND;
            }
            name = names_[static_cast<std::size_t>(id) - 1U];
        }
        std::vector<const char*> kinds;
        const auto wants = [flags](const int flag) {
            return (flags & flag) != 0;
        };
        const bool puts =
            wants(DISPATCH_PROPERTYPUT) || wants(DISPATCH_PROPERTYPUTREF);
        if (wants(DISPATCH_PROPERTYPUTREF)) {
            kinds.push_back("set:");
        }
        if (wants(DISPATCH_PROPERTYPUT)) {
            kinds.push_back("let:");
        }
        if (!puts) {
            kinds = {"call:", "get:"};
        }
        if (given.cNamedArgs > (puts ? 1U : 0U)) {
            return DISP_E_NONAMEDARGS;
        }
        std::vector<LibraryArgument> arguments;
        for (UINT i = given.cArgs; i-- > 0U;) {
            LibraryArgument argument;
            argument.value =
                read_value(ComType{}, &given.rgvarg[i], argument.omitted);
            arguments.push_back(std::move(argument));
        }
        Value value{wfc::detail::Empty{}};
        LibraryFailure failure;
        const bool found =
            std::any_of(kinds.begin(), kinds.end(), [&](const char* kind) {
                return server().program().call(Exported::object(), kind + name,
                                               arguments, value, failure);
            });
        if (!found) {
            return DISP_E_MEMBERNOTFOUND;
        }
        if (failure.number != 0) {
            const HRESULT code = report(failure);
            if (exception == nullptr) {
                return code;
            }
            *exception = EXCEPINFO{};
            exception->scode = code;
            exception->bstrSource =
                SysAllocString(widen(failure.source).c_str());
            exception->bstrDescription =
                SysAllocString(widen(failure.description).c_str());
            exception->bstrHelpFile =
                SysAllocString(widen(failure.help_file).c_str());
            exception->dwHelpContext = static_cast<DWORD>(failure.help_context);
            return DISP_E_EXCEPTION;
        }
        for (UINT i = 0; i < given.cArgs; ++i) {
            const auto& argument = arguments[given.cArgs - 1U - i];
            if (argument.stored && (given.rgvarg[i].vt & VT_BYREF) != 0) {
                static_cast<void>(
                    write_through(given.rgvarg[i], argument.value));
            }
        }
        return result == nullptr || puts
                   ? S_OK
                   : write_value(ComType{}, value, result, false);
    }

    std::vector<std::string> keys_;
    std::vector<std::string> names_;
    ULONG references_{1};
};

// ----- The functions at the head of every vtable -------------------------

[[nodiscard]] Face& face_of(void* const self) {
    return *static_cast<Face*>(self);
}

HRESULT STDMETHODCALLTYPE face_query(void* const self, REFIID wanted,
                                     void** const result) {
    return face_of(self).owner->query(wanted, result);
}

ULONG STDMETHODCALLTYPE face_add(void* const self) {
    return face_of(self).owner->AddRef();
}

ULONG STDMETHODCALLTYPE face_release(void* const self) {
    return face_of(self).owner->Release();
}

HRESULT STDMETHODCALLTYPE face_type_count(void* const /*self*/,
                                          UINT* const count) {
    if (count == nullptr) {
        return E_POINTER;
    }
    *count = 1;
    return S_OK;
}

HRESULT STDMETHODCALLTYPE face_type(void* const self, const UINT index,
                                    const LCID /*locale*/,
                                    ITypeInfo** const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = nullptr;
    if (index != 0U) {
        return DISP_E_BADINDEX;
    }
    *result = face_of(self).type->info.get();
    (*result)->AddRef();
    return S_OK;
}

HRESULT STDMETHODCALLTYPE face_ids(void* const self, REFIID /*reserved*/,
                                   LPOLESTR* const names, const UINT count,
                                   const LCID /*locale*/, DISPID* const ids) {
    return face_of(self).type->info->GetIDsOfNames(names, count, ids);
}

HRESULT STDMETHODCALLTYPE face_invoke(void* const self, const DISPID id,
                                      REFIID /*reserved*/,
                                      const LCID /*locale*/, const WORD flags,
                                      DISPPARAMS* const arguments,
                                      VARIANT* const result,
                                      EXCEPINFO* const exception,
                                      UINT* const bad_argument) {
    return guarded([&] {
        auto& face = face_of(self);
        return face.owner->invoke(face, id, flags, arguments, result, exception,
                                  bad_argument);
    });
}

}  // namespace

const std::vector<const void*>& vtable_head() {
    static const std::vector<const void*> head{
        reinterpret_cast<const void*>(&face_query),
        reinterpret_cast<const void*>(&face_add),
        reinterpret_cast<const void*>(&face_release),
        reinterpret_cast<const void*>(&face_type_count),
        reinterpret_cast<const void*>(&face_type),
        reinterpret_cast<const void*>(&face_ids),
        reinterpret_cast<const void*>(&face_invoke),
    };
    return head;
}

long run_member(const std::uint32_t member,
                const RawArguments* const arguments) {
    return guarded([&] {
        ArgumentReader reader(*arguments);
        auto& face = face_of(
            *static_cast<void* const*>(reader.next(sizeof(void*), false)));
        return face.owner->call(face, member, reader);
    });
}

HRESULT report(const LibraryFailure& failure) {
    ComPointer<ICreateErrorInfo> made;
    ComPointer<IErrorInfo> info;
    if (SUCCEEDED(CreateErrorInfo(made.put())) &&
        SUCCEEDED(made->QueryInterface(IID_IErrorInfo,
                                       reinterpret_cast<void**>(info.put())))) {
        const auto text = [](const std::string& utf8) {
            return widen(utf8);
        };
        made->SetSource(text(failure.source).data());
        made->SetDescription(text(failure.description).data());
        if (!failure.help_file.empty()) {
            made->SetHelpFile(text(failure.help_file).data());
        }
        // The topics of Visual Basic's own errors.
        const bool own = failure.help_context == 0 && failure.number > 0 &&
                         failure.number < 1000;
        made->SetHelpContext(static_cast<DWORD>(own ? 1000000 + failure.number
                                                    : failure.help_context));
        SetErrorInfo(0, info.get());
    }
    return result_of(failure.number);
}

// ----- Server ------------------------------------------------------------

Exported::Exported(Server& server, const LibraryObject object)
    : server_(server), object_(object) {
    server_.program().retain(object_);
    server_.add(object_, this);
    server_.use();
}

Exported::~Exported() {
    server_.remove(object_);
    server_.leave();
    server_.program().release(object_);
}

Server::Server(std::unique_ptr<wfc::compiler::NativeLibrary> program,
               std::unique_ptr<ComLibrary> library)
    : program_(std::move(program)), library_(std::move(library)) {
    program_->context().bridge = this;
    program_->on_event(
        [this](const LibraryObject source, const std::string& name,
               std::vector<Value>& arguments, LibraryFailure& /*failure*/) {
            raise(source, name, arguments);
        });
}

Server::~Server() {
    program_.reset();  // its last objects may still cross the bridge
}

IDispatch* Server::dispatch_of(const LibraryObject object) {
    if (object == nullptr) {
        return nullptr;
    }
    if (const auto found = exported_.find(object); found != exported_.end()) {
        auto* const dispatch = found->second->dispatch();
        dispatch->AddRef();
        return dispatch;
    }
    if (const auto* const type = library_->by_name(program_->class_of(object));
        type != nullptr) {
        return (new Object(*this, *type, object))->dispatch();
    }
    return (new NamedObject(*this, object))->dispatch();
}

IDispatch* Server::new_control(const ComClass& type, LibraryFailure& failure) {
    Value made{wfc::detail::Nothing{}};
    if (!program_->with_engine(
            [&](wfc::detail::NativeEngine& engine,
                wfc::detail::NativeError& error) {
                auto control = engine.create_control(type.name, *this, error);
                if (control) {
                    made = std::move(*control);
                }
                return control.has_value();
            },
            failure)) {
        return nullptr;
    }
    const auto* const instance =
        std::get_if<wfc::detail::ObjectInstance>(&made);
    const LibraryObject object = instance != nullptr
                                     ? program_->control_object(*instance->data)
                                     : nullptr;
    if (object == nullptr) {
        failure.number = 429;
        failure.description = "ActiveX component can't create object";
        failure.source = program_->context().name;
        return nullptr;
    }
    return dispatch_of(object);
}

HRESULT Server::drain() {
    if (failed_) {
        return S_OK;
    }
    const ProgramScope scope(&program_->context());
    use();  // a handler may have the container let go of everything
    LibraryFailure failure;
    const bool good = program_->with_engine(
        [](wfc::detail::NativeEngine& engine, wfc::detail::NativeError& error) {
            return engine.drain_controls(error);
        },
        failure);
    leave();
    if (good) {
        return S_OK;
    }
    // Visual Basic ends the whole process here. The container goes on, and
    // the controls of this file run no more events.
    failed_ = true;
    program_->show(failure);
    return report(failure);
}

void Server::events_wait() {
    static_cast<void>(guarded([&] { return drain(); }));
}

ControlPart* Server::part_of(const wfc::detail::InstanceData& control) const {
    const auto found = exported_.find(program_->control_object(control));
    return found != exported_.end() ? found->second->control() : nullptr;
}

void Server::property_changed(const wfc::detail::InstanceData& control,
                              const std::string& name) {
    if (auto* const part = part_of(control)) {
        part->property_changed(name);
    }
}

void Server::resized(const wfc::detail::InstanceData& control,
                     const double width, const double height) {
    if (auto* const part = part_of(control)) {
        part->resized(width, height);
    }
}

void Server::focus_moved(const wfc::detail::InstanceData& control,
                         const bool inside) {
    if (auto* const part = part_of(control)) {
        part->focus_moved(inside);
    }
}

void Server::add(const LibraryObject object, Exported* const exported) {
    exported_[object] = exported;
}

void Server::remove(const LibraryObject object) {
    exported_.erase(object);
}

void* Server::export_object(wfc::detail::InstanceData& object) {
    const Value value{wfc::detail::ObjectInstance{object.shared_from_this()}};
    return dispatch_of(program_->unwrap(value));
}

std::shared_ptr<wfc::detail::InstanceData> Server::import_object(
    void* const unknown) {
    ComPointer<ServedIdentity> identity;
    if (unknown == nullptr ||
        FAILED(static_cast<IUnknown*>(unknown)->QueryInterface(
            kServedObject, reinterpret_cast<void**>(identity.put()))) ||
        identity->program() != &program_->context()) {
        return nullptr;
    }
    const Value value = program_->wrap(identity->object());
    const auto* const instance =
        std::get_if<wfc::detail::ObjectInstance>(&value);
    return instance != nullptr ? instance->data : nullptr;
}

std::optional<Value> Server::new_record(const std::string& type) {
    return program_->new_record(type);
}

bool Server::export_record(const Value& value, void* const variant) {
    const std::string name = program_->record_type(value);
    const auto* const record =
        name.empty() ? nullptr : library_->record_by_name(name);
    return record != nullptr &&
           SUCCEEDED(
               write_record(*record, value, *static_cast<VARIANT*>(variant)));
}

std::optional<Value> Server::import_record(const void* const variant) {
    const auto& from = *static_cast<const VARIANT*>(variant);
    const bool is_array = (from.vt & VT_ARRAY) != 0;
    SAFEARRAY* const array = !is_array                   ? nullptr
                             : (from.vt & VT_BYREF) != 0 ? *from.pparray
                                                         : from.parray;
    ComPointer<IRecordInfo> of_array;
    if (array != nullptr) {
        static_cast<void>(SafeArrayGetRecordInfo(array, of_array.put()));
    }
    IRecordInfo* const info = is_array ? of_array.get() : from.pRecInfo;
    GUID id{};
    if (info == nullptr || FAILED(info->GetGuid(&id))) {
        return std::nullopt;
    }
    const auto* const record = library_->record_by_id(id);
    if (record == nullptr) {
        return std::nullopt;
    }
    if (is_array) {
        return read_records(*record, array);
    }
    ComType type;
    type.type = VT_RECORD;
    type.record = record;
    bool omitted = false;
    return from.pvRecord == nullptr ? std::optional<Value>{}
                                    : read_value(type, from.pvRecord, omitted);
}

void Server::raise(const LibraryObject source, const std::string& name,
                   std::vector<Value>& arguments) {
    if (const auto found = exported_.find(source); found != exported_.end()) {
        found->second->raise(name, arguments);
    }
}

}  // namespace wfc::activex

#endif
