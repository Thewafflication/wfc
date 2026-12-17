// Interpreter: late-bound COM Automation client (REQ-0286). `CreateObject` and
// `GetObject` reach real COM servers through `IDispatch`; member reads, calls,
// property writes, default members and `For Each` work on the resulting
// objects. Internal to the WFC evaluator; not part of the public API.

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cstring>
#include <map>
#include <utility>

#include "interpreter.hpp"
#include "member_call.hpp"
#include "program_context.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <objbase.h>
#include <ocidl.h>
#include <oleauto.h>
#include <olectl.h>

#include "com_values.hpp"
#endif

namespace wfc::detail {

#ifndef _WIN32

ComObject::~ComObject() = default;

std::optional<Value> Interpreter::com_create_object(const std::string&,
                                                    const std::size_t offset) {
    static_cast<void>(
        raise_runtime(429, "ActiveX component can't create object", offset));
    return std::nullopt;
}

std::optional<Value> Interpreter::com_get_object(const std::string&,
                                                 const std::string&,
                                                 const std::size_t offset) {
    static_cast<void>(
        raise_runtime(429, "ActiveX component can't create object", offset));
    return std::nullopt;
}

std::optional<Value> Interpreter::com_get_member(InstanceData&,
                                                 const std::string&,
                                                 const std::size_t offset) {
    static_cast<void>(raise_runtime(
        438, "Object doesn't support this property or method", offset));
    return std::nullopt;
}

std::optional<Value> Interpreter::com_get_member_with(
    InstanceData&, const std::string&, std::vector<CallArgument>&,
    const std::size_t offset) {
    static_cast<void>(raise_runtime(
        438, "Object doesn't support this property or method", offset));
    return std::nullopt;
}

bool Interpreter::com_serve() {
    return false;
}
void Interpreter::com_serve_loop() {}
void Interpreter::com_unserve() {}
std::string Interpreter::served_clsid(const std::string&) const {
    return {};
}

bool Interpreter::com_put_member(InstanceData&, const std::string&,
                                 std::vector<CallArgument>&, const Value&,
                                 const std::size_t offset) {
    static_cast<void>(raise_runtime(
        438, "Object doesn't support this property or method", offset));
    return false;
}

Value Interpreter::com_wrap_unknown(void*) {
    return Value{Nothing{}};
}

std::string Interpreter::com_progid_to_clsid(const std::string&) {
    return {};
}

std::optional<Value> Interpreter::com_call_by_name(InstanceData&,
                                                   const std::string&, int,
                                                   std::vector<CallArgument>&,
                                                   const std::size_t offset) {
    static_cast<void>(raise_runtime(
        438, "Object doesn't support this property or method", offset));
    return std::nullopt;
}

bool wfc_registry_write(const std::string&, const std::string&,
                        const std::string&, const std::string&) {
    return false;
}
std::optional<std::string> wfc_registry_read(const std::string&,
                                             const std::string&,
                                             const std::string&) {
    return std::nullopt;
}
void wfc_registry_delete(const std::string&) {}

bool Interpreter::com_member_statement(const Value&, const std::string&,
                                       const std::size_t offset,
                                       const std::optional<std::string>&) {
    static_cast<void>(raise_runtime(
        438, "Object doesn't support this property or method", offset));
    return false;
}

bool Interpreter::com_set_member(const Value&, const std::string&,
                                 const std::size_t offset) {
    static_cast<void>(raise_runtime(
        438, "Object doesn't support this property or method", offset));
    return false;
}

std::optional<Value> Interpreter::com_default_member(InstanceData&,
                                                     const std::size_t offset) {
    static_cast<void>(raise_runtime(
        438, "Object doesn't support this property or method", offset));
    return std::nullopt;
}

std::optional<ArrayValue> Interpreter::com_enumerate(InstanceData&,
                                                     const std::size_t offset) {
    static_cast<void>(raise_runtime(
        438, "Object doesn't support this property or method", offset));
    return std::nullopt;
}

std::string Interpreter::com_type_name(InstanceData&) {
    return "Object";
}

void Interpreter::com_default_value(Value&) {}

bool Interpreter::com_let_value(Value&, std::size_t) {
    return true;
}

void Interpreter::register_type_libraries() {}

bool Interpreter::com_cast(Value&, const std::string&) const {
    return true;
}

bool Interpreter::com_has_interface(const InstanceData&,
                                    const std::string&) const {
    return true;
}

std::vector<std::pair<std::string, std::string>> type_library_constants(
    const std::vector<std::string>&, const std::string&) {
    return {};
}

std::set<std::string> type_library_classes(const std::vector<std::string>&,
                                           const std::string&) {
    return {};
}

bool Interpreter::com_connect_events(InstanceData&) {
    return false;
}

void Interpreter::com_pump_messages() {}

#else

namespace {

// COM is initialized (single-threaded apartment) once per interpreter thread
// the first time an Automation call needs it, and torn down with the thread.
struct ComApartment {
    ComApartment() {
        const HRESULT result =
            CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        initialized = SUCCEEDED(result);
    }
    ~ComApartment() {
        if (initialized) {
            CoUninitialize();
        }
    }
    bool initialized{};
};

void ensure_apartment() {
    if (current_program().library) {
        return;  // the thread is the one of the program that uses the DLL
    }
    thread_local const ComApartment apartment;
    static_cast<void>(apartment);
}

[[nodiscard]] std::wstring widen(const std::string& text) {
    if (text.empty()) {
        return {};
    }
    const int length = MultiByteToWideChar(
        CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        wide.data(), length);
    return wide;
}

[[nodiscard]] std::string narrow(const wchar_t* text, const std::size_t count) {
    if (text == nullptr || count == 0U) {
        return {};
    }
    const int length =
        WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(count), nullptr,
                            0, nullptr, nullptr);
    std::string narrow_text(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(count),
                        narrow_text.data(), length, nullptr, nullptr);
    return narrow_text;
}

[[nodiscard]] std::string narrow(const BSTR text) {
    return text == nullptr ? std::string{} : narrow(text, SysStringLen(text));
}

[[nodiscard]] IDispatch* dispatch_of(const ComObject& object) {
    return static_cast<IDispatch*>(object.dispatch);
}

// Live wrappers by the server object's IUnknown identity and the interface
// (none: the default one), for each program: the events of an object go to the
// program that holds the wrapper.
using WrapperRegistry =
    std::map<std::pair<void*, ComInterfaceId>, std::weak_ptr<InstanceData>>;

[[nodiscard]] const std::shared_ptr<void>& wrapper_registry() {
    auto& wrappers = current_program().com_wrappers;
    if (wrappers == nullptr) {
        wrappers = std::make_shared<WrapperRegistry>();
    }
    return wrappers;
}

[[nodiscard]] ComInterfaceId interface_id_of(const GUID& guid) {
    ComInterfaceId id{};
    static_assert(sizeof(guid) == sizeof(id));
    std::memcpy(id.data(), &guid, sizeof(guid));
    return id;
}

[[nodiscard]] GUID guid_of_interface(const ComInterfaceId& id) {
    GUID guid{};
    std::memcpy(&guid, id.data(), sizeof(guid));
    return guid;
}

// The interface an `IDispatch` stands for, as its type information says (all
// zero when it says nothing).
[[nodiscard]] ComInterfaceId dispatch_interface(IDispatch* const dispatch) {
    ComInterfaceId id{};
    ITypeInfo* info = nullptr;
    if (FAILED(dispatch->GetTypeInfo(0, LOCALE_USER_DEFAULT, &info)) ||
        info == nullptr) {
        return id;
    }
    TYPEATTR* attributes = nullptr;
    if (SUCCEEDED(info->GetTypeAttr(&attributes)) && attributes != nullptr) {
        id = interface_id_of(attributes->guid);
        info->ReleaseTypeAttr(attributes);
    }
    info->Release();
    return id;
}

[[nodiscard]] std::shared_ptr<InstanceData> live_wrapper(
    void* const identity, const ComInterfaceId& id) {
    if (identity == nullptr) {
        return nullptr;
    }
    const auto& registry =
        *static_cast<const WrapperRegistry*>(wrapper_registry().get());
    const auto found = registry.find({identity, id});
    return found != registry.end() ? found->second.lock() : nullptr;
}

// A new wrapper of the interface `id` (none: the default one) of an object.
// It takes over the caller's reference to `pointer`.
[[nodiscard]] std::shared_ptr<InstanceData> new_wrapper(
    void* const pointer, void* const identity, const ComInterfaceId& id) {
    const auto wrappers = wrapper_registry();
    auto data = std::make_shared<InstanceData>();
    data->class_name = "wfccom";
    data->com = std::make_shared<ComObject>(pointer);
    data->com->interface_id = id;
    data->com->identity = identity;
    data->com->wrappers = wrappers;
    if (identity != nullptr) {
        (*static_cast<WrapperRegistry*>(wrappers.get()))[{identity, id}] = data;
    }
    return data;
}

// The default interface of the object behind a default wrapper.
[[nodiscard]] const ComInterfaceId& default_interface(ComObject& object) {
    if (!object.default_id.has_value()) {
        object.default_id = dispatch_interface(dispatch_of(object));
    }
    return *object.default_id;
}

// Wraps `dispatch` (AddRef'd here) as an interpreter object value. While a
// wrapper is alive the same interface of the same server object yields it
// again. A server may hand out the `IDispatch` of another interface than the
// default one (a member `As IShape`); calls keep going to that one, as Visual
// Basic keeps the pointer it was given.
[[nodiscard]] Value wrap_dispatch(IDispatch* dispatch) {
    if (dispatch == nullptr) {
        return Value{Nothing{}};
    }
    if (auto* const bridge = current_program().bridge; bridge != nullptr) {
        if (auto own = bridge->import_object(dispatch)) {
            return Value{ObjectInstance{std::move(own)}};
        }
    }
    void* identity = nullptr;
    IUnknown* unknown = nullptr;
    if (SUCCEEDED(dispatch->QueryInterface(
            IID_IUnknown, reinterpret_cast<void**>(&unknown)))) {
        identity = unknown;
        unknown->Release();
    }
    auto main = live_wrapper(identity, ComInterfaceId{});
    if (main != nullptr && main->com->dispatch == dispatch) {
        return Value{ObjectInstance{std::move(main)}};
    }
    IDispatch* standard = nullptr;
    if (identity == nullptr ||
        FAILED(dispatch->QueryInterface(IID_IDispatch,
                                        reinterpret_cast<void**>(&standard))) ||
        standard == nullptr) {
        standard = dispatch;
        standard->AddRef();
    }
    if (standard != dispatch) {
        const auto given = dispatch_interface(dispatch);
        if (given != ComInterfaceId{}) {
            const auto usual = main != nullptr ? default_interface(*main->com)
                                               : dispatch_interface(standard);
            if (usual != ComInterfaceId{} && given != usual) {
                standard->Release();
                if (auto existing = live_wrapper(identity, given)) {
                    return Value{ObjectInstance{std::move(existing)}};
                }
                dispatch->AddRef();
                return Value{
                    ObjectInstance{new_wrapper(dispatch, identity, given)}};
            }
        }
    }
    if (main != nullptr) {
        standard->Release();
        return Value{ObjectInstance{std::move(main)}};
    }
    return Value{
        ObjectInstance{new_wrapper(standard, identity, ComInterfaceId{})}};
}

[[nodiscard]] Value variant_to_value(const VARIANT& variant);

[[nodiscard]] Value safearray_to_value(SAFEARRAY* array) {
    if (array == nullptr) {
        return Value{Empty{}};
    }
    VARTYPE element_type = VT_VARIANT;
    SafeArrayGetVartype(array, &element_type);
    const UINT dimensions = SafeArrayGetDim(array);
    ArrayValue result{};
    // SAFEARRAY(VT_UI1) comes back as a Byte(); anything else as Variants.
    result.is_variant_element = element_type != VT_UI1;
    result.element_type_index =
        element_type == VT_UI1 ? Value{Byte{}}.index() : Value{Empty{}}.index();
    std::vector<std::pair<LONG, LONG>> bounds;
    std::size_t total = 1U;
    for (UINT d = 1; d <= dimensions; ++d) {
        LONG low = 0;
        LONG high = -1;
        SafeArrayGetLBound(array, d, &low);
        SafeArrayGetUBound(array, d, &high);
        bounds.emplace_back(low, high);
        total *= high >= low ? static_cast<std::size_t>(high - low + 1) : 0U;
    }
    // SAFEARRAY API index 0 is the right-most dimension (see
    // SafeArrayGetElement). Walk the VB-order (row-major) positions and map
    // each to an API index.
    std::vector<LONG> position(dimensions);
    for (UINT d = 0; d < dimensions; ++d) {
        position[d] = bounds[d].first;
    }
    result.elements.reserve(total);
    for (std::size_t n = 0; n < total; ++n) {
        std::vector<LONG> api_index(dimensions);
        for (UINT d = 0; d < dimensions; ++d) {
            api_index[dimensions - 1U - d] = position[d];
        }
        VARIANT element;
        VariantInit(&element);
        if (element_type == VT_VARIANT) {
            SafeArrayGetElement(array, api_index.data(), &element);
        } else if (element_type == VT_DISPATCH || element_type == VT_UNKNOWN) {
            IUnknown* unknown = nullptr;
            SafeArrayGetElement(array, api_index.data(), &unknown);
            if (unknown != nullptr) {
                IDispatch* dispatch = nullptr;
                unknown->QueryInterface(IID_IDispatch,
                                        reinterpret_cast<void**>(&dispatch));
                unknown->Release();
                element.vt = VT_DISPATCH;
                element.pdispVal = dispatch;
            }
        } else if (element_type == VT_BSTR) {
            BSTR text = nullptr;
            SafeArrayGetElement(array, api_index.data(), &text);
            element.vt = VT_BSTR;
            element.bstrVal = text;
        } else if (element_type != VT_DECIMAL) {
            SafeArrayGetElement(array, api_index.data(), &element.llVal);
            element.vt = element_type;
        }
        result.elements.push_back(variant_to_value(element));
        VariantClear(&element);
        for (UINT d = dimensions; d-- > 0U;) {
            if (position[d] < bounds[d].second) {
                ++position[d];
                break;
            }
            position[d] = bounds[d].first;
        }
    }
    if (dimensions == 1U) {
        result.lower_bound = bounds[0].first;
    } else {
        for (const auto& [low, high] : bounds) {
            result.dimensions.emplace_back(low, high);
        }
    }
    return Value{std::move(result)};
}

[[nodiscard]] Value variant_to_value(const VARIANT& variant) {
    if ((variant.vt & VT_TYPEMASK) == VT_RECORD) {
        auto* const bridge = current_program().bridge;
        auto record = bridge != nullptr ? bridge->import_record(&variant)
                                        : std::optional<Value>{};
        return record.value_or(Value{Empty{}});
    }
    if ((variant.vt & VT_ARRAY) != 0) {
        SAFEARRAY* array =
            (variant.vt & VT_BYREF) != 0 ? *variant.pparray : variant.parray;
        return safearray_to_value(array);
    }
    const bool by_reference = (variant.vt & VT_BYREF) != 0;
    switch (variant.vt & VT_TYPEMASK) {
        case VT_EMPTY:
            return Value{Empty{}};
        case VT_NULL:
            return Value{Null{}};
        case VT_I2:
            return Value{by_reference ? *variant.piVal : variant.iVal};
        case VT_I4:
        case VT_INT:
            return Value{static_cast<Integer>(by_reference ? *variant.plVal
                                                           : variant.lVal)};
        case VT_R4:
            return Value{by_reference ? *variant.pfltVal : variant.fltVal};
        case VT_R8:
            return Value{by_reference ? *variant.pdblVal : variant.dblVal};
        case VT_CY:
            return Value{Currency{
                (by_reference ? *variant.pcyVal : variant.cyVal).int64}};
        case VT_DATE:
            return Value{
                DateValue{by_reference ? *variant.pdate : variant.date}};
        case VT_BSTR:
            return Value{
                narrow(by_reference ? *variant.pbstrVal : variant.bstrVal)};
        case VT_BOOL:
            return Value{(by_reference ? *variant.pboolVal : variant.boolVal) !=
                         VARIANT_FALSE};
        case VT_ERROR:
            return Value{ErrorValue{static_cast<std::int32_t>(
                by_reference ? *variant.pscode : variant.scode)}};
        case VT_UI1:
            return Value{Byte{by_reference ? *variant.pbVal : variant.bVal}};
        case VT_I1:
            return Value{static_cast<Int16>(by_reference ? *variant.pcVal
                                                         : variant.cVal)};
        case VT_UI2:
            return Value{static_cast<Integer>(by_reference ? *variant.puiVal
                                                           : variant.uiVal)};
        case VT_UI4:
        case VT_UINT: {
            const ULONG number = by_reference ? *variant.pulVal : variant.ulVal;
            if (number <= 0x7FFFFFFFUL) {
                return Value{static_cast<Integer>(number)};
            }
            return Value{static_cast<double>(number)};
        }
        case VT_I8:
            return Value{static_cast<double>(by_reference ? *variant.pllVal
                                                          : variant.llVal)};
        case VT_UI8:
            return Value{static_cast<double>(by_reference ? *variant.pullVal
                                                          : variant.ullVal)};
        case VT_DECIMAL: {
            double number = 0.0;
            VarR8FromDec(by_reference ? variant.pdecVal : &variant.decVal,
                         &number);
            return Value{number};
        }
        case VT_DISPATCH: {
            IDispatch* dispatch =
                by_reference ? *variant.ppdispVal : variant.pdispVal;
            return wrap_dispatch(dispatch);
        }
        case VT_UNKNOWN: {
            IUnknown* unknown =
                by_reference ? *variant.ppunkVal : variant.punkVal;
            if (unknown == nullptr) {
                return Value{Nothing{}};
            }
            IDispatch* dispatch = nullptr;
            if (SUCCEEDED(unknown->QueryInterface(
                    IID_IDispatch, reinterpret_cast<void**>(&dispatch)))) {
                Value wrapped = wrap_dispatch(dispatch);
                dispatch->Release();
                return wrapped;
            }
            return Value{Nothing{}};
        }
        case VT_VARIANT:
            if (by_reference && variant.pvarVal != nullptr) {
                return variant_to_value(*variant.pvarVal);
            }
            return Value{Empty{}};
        default:
            return Value{Empty{}};
    }
}

// Converts `value` into `out` (which must be VT_EMPTY). Returns false when the
// value has no Automation representation (an object that is not a COM object).
[[nodiscard]] bool value_to_variant(const Value& value, VARIANT& out) {
    VariantInit(&out);
    if (std::holds_alternative<Empty>(value)) {
        return true;
    }
    if (std::holds_alternative<Null>(value)) {
        out.vt = VT_NULL;
        return true;
    }
    if (const auto* number = std::get_if<Integer>(&value)) {
        out.vt = VT_I4;
        out.lVal = *number;
        return true;
    }
    if (const auto* number = std::get_if<Int16>(&value)) {
        out.vt = VT_I2;
        out.iVal = *number;
        return true;
    }
    if (const auto* number = std::get_if<Byte>(&value)) {
        out.vt = VT_UI1;
        out.bVal = *number;
        return true;
    }
    if (const auto* flag = std::get_if<bool>(&value)) {
        out.vt = VT_BOOL;
        out.boolVal = *flag ? VARIANT_TRUE : VARIANT_FALSE;
        return true;
    }
    if (const auto* number = std::get_if<double>(&value)) {
        out.vt = VT_R8;
        out.dblVal = *number;
        return true;
    }
    if (const auto* number = std::get_if<float>(&value)) {
        out.vt = VT_R4;
        out.fltVal = *number;
        return true;
    }
    if (const auto* money = std::get_if<Currency>(&value)) {
        out.vt = VT_CY;
        out.cyVal.int64 = money->scaled;
        return true;
    }
    if (const auto* decimal = std::get_if<Decimal>(&value)) {
        out.vt = VT_R8;
        out.dblVal = as_double(Value{*decimal});
        return true;
    }
    if (const auto* date = std::get_if<DateValue>(&value)) {
        out.vt = VT_DATE;
        out.date = date->serial;
        return true;
    }
    if (const auto* error = std::get_if<ErrorValue>(&value)) {
        out.vt = VT_ERROR;
        out.scode = error->code;
        return true;
    }
    if (const auto* text = std::get_if<std::string>(&value)) {
        const auto wide = widen(*text);
        out.vt = VT_BSTR;
        out.bstrVal =
            SysAllocStringLen(wide.data(), static_cast<UINT>(wide.size()));
        return true;
    }
    if (std::holds_alternative<Nothing>(value)) {
        out.vt = VT_DISPATCH;
        out.pdispVal = nullptr;
        return true;
    }
    if (const auto* object = std::get_if<ObjectInstance>(&value)) {
        if (object->data == nullptr) {
            return false;
        }
        if (object->data->com == nullptr) {
            auto* const bridge = current_program().bridge;
            if (bridge != nullptr && bridge->export_record(value, &out)) {
                return true;
            }
            void* const made = bridge != nullptr
                                   ? bridge->export_object(*object->data)
                                   : nullptr;
            if (made == nullptr) {
                return false;
            }
            out.vt = VT_DISPATCH;
            out.pdispVal = static_cast<IDispatch*>(made);
            return true;
        }
        auto* const dispatch = dispatch_of(*object->data->com);
        dispatch->AddRef();
        if (object->data->com->unknown) {
            out.vt = VT_UNKNOWN;
            out.punkVal = dispatch;
            return true;
        }
        out.vt = VT_DISPATCH;
        out.pdispVal = dispatch;
        return true;
    }
    if (const auto* array = std::get_if<ArrayValue>(&value)) {
        if (auto* const bridge = current_program().bridge;
            bridge != nullptr && array->is_object_element &&
            bridge->export_record(value, &out)) {
            return true;
        }
        const std::size_t dimensions =
            array->dimensions.empty() ? 1U : array->dimensions.size();
        std::vector<SAFEARRAYBOUND> bounds(dimensions);
        std::vector<LONG> lows(dimensions);
        if (array->dimensions.empty()) {
            bounds[0].cElements = static_cast<ULONG>(array->elements.size());
            bounds[0].lLbound = array->lower_bound;
            lows[0] = array->lower_bound;
        } else {
            // API bound 0 is the right-most dimension.
            for (std::size_t d = 0; d < dimensions; ++d) {
                const auto& [low, high] = array->dimensions[d];
                bounds[dimensions - 1U - d].lLbound = low;
                bounds[dimensions - 1U - d].cElements =
                    high >= low ? static_cast<ULONG>(high - low + 1) : 0UL;
                lows[d] = low;
            }
        }
        // A Byte() goes as SAFEARRAY(VT_UI1), the binary data of COM.
        const bool bytes = !array->is_variant_element &&
                           !array->is_object_element &&
                           array->element_type_index == Value{Byte{}}.index();
        const auto element_type =
            static_cast<VARTYPE>(bytes ? VT_UI1 : VT_VARIANT);
        SAFEARRAY* created = SafeArrayCreate(
            element_type, static_cast<UINT>(dimensions), bounds.data());
        if (created == nullptr) {
            return false;
        }
        std::vector<LONG> position = lows;
        for (const auto& element : array->elements) {
            std::vector<LONG> api_index(dimensions);
            for (std::size_t d = 0; d < dimensions; ++d) {
                api_index[dimensions - 1U - d] = position[d];
            }
            if (bytes) {
                const auto* held = std::get_if<Byte>(&element);
                Byte one = held != nullptr ? *held : Byte{};
                SafeArrayPutElement(created, api_index.data(), &one);
            } else {
                VARIANT converted;
                if (!value_to_variant(element, converted)) {
                    VariantClear(&converted);
                    SafeArrayDestroy(created);
                    return false;
                }
                SafeArrayPutElement(created, api_index.data(), &converted);
                VariantClear(&converted);
            }
            for (std::size_t d = dimensions; d-- > 0U;) {
                const LONG high =
                    array->dimensions.empty()
                        ? lows[0] + static_cast<LONG>(array->elements.size()) -
                              1
                        : array->dimensions[d].second;
                if (position[d] < high) {
                    ++position[d];
                    break;
                }
                position[d] = lows[d];
            }
        }
        out.vt = static_cast<VARTYPE>(VT_ARRAY | element_type);
        out.parray = created;
        return true;
    }
    return false;
}

}  // namespace

Value value_of_variant(const VARIANT& variant) {
    return variant_to_value(variant);
}

bool variant_of_value(const Value& value, VARIANT& out) {
    return value_to_variant(value, out);
}

namespace {

struct ComFailure {
    Integer number{};
    std::string description;
    std::string source;
    std::string help_file;
    Integer help_context{};
};

[[nodiscard]] ComFailure failure_for(const HRESULT result,
                                     const EXCEPINFO& exception,
                                     const UINT bad_argument) {
    static_cast<void>(bad_argument);
    ComFailure failure;
    switch (result) {
        case DISP_E_MEMBERNOTFOUND:
        case DISP_E_UNKNOWNNAME:
            failure.number = 438;
            failure.description =
                "Object doesn't support this property or method";
            break;
        case DISP_E_TYPEMISMATCH:
            failure.number = 13;
            failure.description = "Type mismatch";
            break;
        case DISP_E_BADPARAMCOUNT:
            failure.number = 450;
            failure.description =
                "Wrong number of arguments or invalid "
                "property assignment";
            break;
        case DISP_E_PARAMNOTOPTIONAL:
            failure.number = 449;
            failure.description = "Argument not optional";
            break;
        case DISP_E_NONAMEDARGS:
            failure.number = 446;
            failure.description = "Object doesn't support named arguments";
            break;
        case DISP_E_NOTACOLLECTION:
            failure.number = 451;
            failure.description =
                "Property let procedure not defined and property get "
                "procedure did not return an object";
            break;
        case DISP_E_BADVARTYPE:
            failure.number = 458;
            failure.description =
                "Variable uses an Automation type not supported in Visual "
                "Basic";
            break;
        case DISP_E_OVERFLOW:
            failure.number = 6;
            failure.description = "Overflow";
            break;
        case DISP_E_EXCEPTION: {
            const HRESULT code = exception.scode != 0
                                     ? exception.scode
                                     : static_cast<HRESULT>(exception.wCode);
            // 0x800A0000 plus a number of Visual Basic's: that number.
            failure.number = static_cast<Integer>(
                (static_cast<std::uint32_t>(code) & 0xFFFF0000U) == 0x800A0000U
                    ? code & 0xFFFF
                    : code);
            failure.description = narrow(exception.bstrDescription);
            failure.source = narrow(exception.bstrSource);
            failure.help_file = narrow(exception.bstrHelpFile);
            failure.help_context =
                static_cast<Integer>(exception.dwHelpContext);
            if (failure.description.empty()) {
                failure.description = "Automation error";
            }
            break;
        }
        default:
            failure.number = static_cast<Integer>(result);
            failure.description = "Automation error";
            break;
    }
    return failure;
}

}  // namespace

namespace {

// What ComObject needs of its event sink before the sink is defined.
struct ComEventSinkBase : IDispatch {
    virtual void detach() noexcept = 0;
};

}  // namespace

ComObject::~ComObject() {
    if (identity != nullptr && wrappers != nullptr) {
        auto& registry = *static_cast<WrapperRegistry*>(wrappers.get());
        const auto found = registry.find({identity, interface_id});
        if (found != registry.end() && found->second.expired()) {
            registry.erase(found);
        }
    }
    if (event_sink != nullptr) {
        static_cast<ComEventSinkBase*>(event_sink)->detach();
    }
    if (connection_point != nullptr) {
        auto* const point = static_cast<IConnectionPoint*>(connection_point);
        point->Unadvise(event_cookie);
        point->Release();
    }
    if (event_sink != nullptr) {
        static_cast<ComEventSinkBase*>(event_sink)->Release();
    }
    if (dispatch != nullptr) {
        static_cast<IDispatch*>(dispatch)->Release();
    }
}

namespace {

[[nodiscard]] ITypeInfo* caller_of(const ComObject& object) {
    return static_cast<ITypeInfo*>(object.interface_info.get());
}

// `IDispatch::Invoke` for the interface the wrapper stands for.
[[nodiscard]] HRESULT invoke_dispid(const ComObject& object, const DISPID id,
                                    const WORD flags, DISPPARAMS& params,
                                    VARIANT* const returned,
                                    EXCEPINFO& exception, UINT& bad_argument) {
    if (auto* const info = caller_of(object)) {
        SetErrorInfo(0, nullptr);
        return info->Invoke(object.dispatch, id, flags, &params, returned,
                            &exception, &bad_argument);
    }
    return dispatch_of(object)->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT, flags,
                                       &params, returned, &exception,
                                       &bad_argument);
}

// The types of the parameters of a member, in their order, as the type
// information describes them; `by_address` says the parameter is a pointer.
struct ParameterType {
    VARTYPE type{VT_VARIANT};
    bool by_address{};
};

[[nodiscard]] std::vector<ParameterType> parameter_types(ITypeInfo& info,
                                                         const DISPID id,
                                                         const WORD flags) {
    std::vector<ParameterType> types;
    TYPEATTR* attributes = nullptr;
    if (FAILED(info.GetTypeAttr(&attributes)) || attributes == nullptr) {
        return types;
    }
    const WORD functions = attributes->cFuncs;
    info.ReleaseTypeAttr(attributes);
    for (WORD i = 0; i < functions; ++i) {
        FUNCDESC* function = nullptr;
        if (FAILED(info.GetFuncDesc(i, &function)) || function == nullptr) {
            continue;
        }
        const bool wanted = function->memid == id &&
                            (static_cast<WORD>(function->invkind) & flags) != 0;
        for (SHORT p = 0; wanted && p < function->cParams; ++p) {
            const TYPEDESC& type = function->lprgelemdescParam[p].tdesc;
            const bool by_address = type.vt == VT_PTR;
            types.push_back(ParameterType{
                by_address ? type.lptdesc->vt : type.vt, by_address});
        }
        info.ReleaseFuncDesc(function);
        if (wanted) {
            break;
        }
    }
    return types;
}

// ITypeInfo::Invoke takes a variable only for a parameter of the same type;
// Visual Basic converts it, there and back. `copy` holds the value of the
// variable and `argument` refers to it.
void fit_reference(const ParameterType& type, VARIANT& argument,
                   VARIANT& copy) {
    if (type.type == VT_VARIANT && type.by_address) {
        return;
    }
    if (!type.by_address) {
        argument = copy;  // the value; `copy` stays the owner
        return;
    }
    switch (type.type) {
        case VT_I2:
        case VT_I4:
        case VT_R4:
        case VT_R8:
        case VT_CY:
        case VT_DATE:
        case VT_BSTR:
        case VT_BOOL:
        case VT_UI1:
        case VT_I1:
        case VT_UI2:
        case VT_UI4:
        case VT_INT:
        case VT_UINT:
            break;
        default:
            argument = copy;
            return;
    }
    if (SUCCEEDED(VariantChangeType(&copy, &copy, 0, type.type))) {
        argument.vt = static_cast<VARTYPE>(VT_BYREF | type.type);
        argument.byref = &copy.llVal;
    }
}

[[nodiscard]] bool ids_for(ComObject& object, const std::string& member,
                           const std::vector<CallArgument>& arguments,
                           std::vector<DISPID>& ids, HRESULT& result) {
    std::vector<std::wstring> names;
    names.push_back(widen(member));
    for (const auto& argument : arguments) {
        if (!argument.name.empty()) {
            names.push_back(widen(argument.name));
        }
    }
    std::vector<LPOLESTR> pointers;
    pointers.reserve(names.size());
    for (auto& name : names) {
        pointers.push_back(name.data());
    }
    ids.assign(names.size(), DISPID_UNKNOWN);
    if (names.size() == 1U) {
        const auto cached = object.dispids.find(member);
        if (cached != object.dispids.end()) {
            ids[0] = cached->second;
            result = S_OK;
            return true;
        }
    }
    auto* const info = caller_of(object);
    result =
        info != nullptr
            ? info->GetIDsOfNames(pointers.data(),
                                  static_cast<UINT>(pointers.size()),
                                  ids.data())
            : dispatch_of(object)->GetIDsOfNames(
                  IID_NULL, pointers.data(), static_cast<UINT>(pointers.size()),
                  LOCALE_USER_DEFAULT, ids.data());
    if (FAILED(result)) {
        return false;
    }
    if (names.size() == 1U) {
        object.dispids.emplace(member, ids[0]);
    }
    return true;
}

// Runs one Invoke; on success `result` is the converted return value.
struct InvokeOutcome {
    bool ok{};
    Value result{Empty{}};
    ComFailure failure;
};

[[nodiscard]] InvokeOutcome invoke_member(InstanceData& instance,
                                          const std::string& member,
                                          const WORD flags,
                                          std::vector<CallArgument>& arguments,
                                          const Value* put_value) {
    InvokeOutcome outcome;
    ensure_apartment();
    ComObject& object = *instance.com;
    std::vector<DISPID> ids;
    HRESULT status = S_OK;
    DISPID member_id = DISPID_VALUE;
    std::vector<DISPID> named_ids;
    if (!member.empty()) {
        if (!ids_for(object, member, arguments, ids, status)) {
            HRESULT alone = S_OK;
            if (status == DISP_E_UNKNOWNNAME && ids.size() > 1U &&
                ids_for(object, member, {}, ids, alone)) {
                // The member is there: one of the arguments is not.
                outcome.failure.number = 448;
                outcome.failure.description = "Named argument not found";
                return outcome;
            }
            outcome.failure = failure_for(
                status == DISP_E_UNKNOWNNAME ? DISP_E_MEMBERNOTFOUND : status,
                EXCEPINFO{}, 0);
            return outcome;
        }
        member_id = ids[0];
        for (std::size_t i = 1; i < ids.size(); ++i) {
            named_ids.push_back(ids[i]);
        }
    }

    // IDispatch wants arguments right to left; named arguments come first
    // in that array, in the order of their DISPIDs.
    std::vector<std::size_t> positional;
    std::vector<std::size_t> named;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        (arguments[i].name.empty() ? positional : named).push_back(i);
    }
    const bool is_put =
        (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) != 0;
    std::vector<VARIANT> storage(arguments.size() + (is_put ? 1U : 0U));
    std::vector<bool> by_reference(storage.size(), false);
    std::vector<VARIANT> reference_copies(storage.size());
    for (auto& v : storage) {
        VariantInit(&v);
    }
    for (auto& v : reference_copies) {
        VariantInit(&v);
    }
    const auto cleanup = [&] {
        for (std::size_t i = 0; i < storage.size(); ++i) {
            if (!by_reference[i]) {
                VariantClear(&storage[i]);
            }
        }
        for (auto& v : reference_copies) {
            VariantClear(&v);
        }
    };
    std::size_t slot = 0;
    const auto place = [&](const CallArgument& argument) -> bool {
        VARIANT& target = storage[slot];
        if (argument.omitted) {
            target.vt = VT_ERROR;
            target.scode = DISP_E_PARAMNOTFOUND;
        } else if (argument.byref_target != nullptr && !is_put) {
            // A variable argument is passed by reference so an [out] or
            // [in, out] parameter can write back.
            if (!value_to_variant(*argument.byref_target,
                                  reference_copies[slot])) {
                return false;
            }
            by_reference[slot] = true;
            target.vt = VT_BYREF | VT_VARIANT;
            target.pvarVal = &reference_copies[slot];
        } else if (!value_to_variant(argument.value, target)) {
            return false;
        }
        ++slot;
        return true;
    };
    bool converted = true;
    std::vector<const CallArgument*> in_order;
    for (std::size_t k = named.size(); k-- > 0U;) {
        in_order.push_back(&arguments[named[k]]);
    }
    for (std::size_t k = positional.size(); k-- > 0U;) {
        in_order.push_back(&arguments[positional[k]]);
    }
    std::vector<std::size_t> slot_of_argument(arguments.size());
    for (const CallArgument* argument : in_order) {
        slot_of_argument[static_cast<std::size_t>(argument -
                                                  arguments.data())] = slot;
        if (!place(*argument)) {
            converted = false;
            break;
        }
    }
    if (converted && is_put) {
        // The assigned value is the right-most (first in source order after
        // the index arguments) element; it sits at the end of the array.
        CallArgument value_argument{*put_value, nullptr, false, {}};
        // Reuse `place` with a by-value argument.
        if (!place(value_argument)) {
            converted = false;
        }
    }
    if (!converted) {
        cleanup();
        outcome.failure = failure_for(DISP_E_TYPEMISMATCH, EXCEPINFO{}, 0);
        return outcome;
    }

    DISPPARAMS params{};
    params.cArgs = static_cast<UINT>(slot);
    params.rgvarg = slot == 0U ? nullptr : storage.data();
    std::vector<DISPID> all_named;
    if (is_put) {
        all_named.push_back(DISPID_PROPERTYPUT);  // the value has this name
    }
    // Named arguments occupy the first `named.size()` array slots.
    for (std::size_t k = named.size(); k-- > 0U;) {
        all_named.push_back(named_ids[k]);
    }
    if (is_put) {
        // IDispatch requires the named (value) argument first in the array.
        // Rotate: move the final slot (the value) to the front.
        std::rotate(storage.begin(), storage.begin() + (slot - 1U),
                    storage.begin() + slot);
        std::rotate(by_reference.begin(), by_reference.begin() + (slot - 1U),
                    by_reference.begin() + slot);
        std::rotate(reference_copies.begin(),
                    reference_copies.begin() + (slot - 1U),
                    reference_copies.begin() + slot);
    }
    if (!all_named.empty()) {
        params.cNamedArgs = static_cast<UINT>(all_named.size());
        params.rgdispidNamedArgs = all_named.data();
    }

    // The types the variables had before they were made to fit.
    std::vector<VARTYPE> given_types(storage.size(), VT_EMPTY);
    if (auto* const info = caller_of(object);
        info != nullptr && !is_put &&
        std::find(by_reference.begin(), by_reference.end(), true) !=
            by_reference.end()) {
        // The positional arguments, the last one first, follow the named ones.
        const auto types = parameter_types(*info, member_id, flags);
        for (std::size_t k = 0; k < positional.size(); ++k) {
            const std::size_t at = slot_of_argument[positional[k]];
            if (by_reference[at] && k < types.size()) {
                const VARTYPE given = reference_copies[at].vt;
                fit_reference(types[k], storage[at], reference_copies[at]);
                if (storage[at].vt != (VT_BYREF | VT_VARIANT)) {
                    given_types[at] = given;
                }
            }
        }
    }

    VARIANT returned;
    VariantInit(&returned);
    EXCEPINFO exception{};
    UINT bad_argument = 0;
    status =
        invoke_dispid(object, member_id, flags, params,
                      is_put ? nullptr : &returned, exception, bad_argument);
    if (status == DISP_E_MEMBERNOTFOUND && !is_put &&
        (flags & DISPATCH_PROPERTYGET) != 0 && (flags & DISPATCH_METHOD) != 0) {
        // Some servers accept only one of the two kinds.
        status = invoke_dispid(object, member_id, DISPATCH_METHOD, params,
                               &returned, exception, bad_argument);
    }
    if (FAILED(status)) {
        outcome.failure = failure_for(status, exception, bad_argument);
        SysFreeString(exception.bstrSource);
        SysFreeString(exception.bstrDescription);
        SysFreeString(exception.bstrHelpFile);
        cleanup();
        VariantClear(&returned);
        return outcome;
    }
    // Copy ByRef results back to the caller's variables.
    bool fits = true;
    if (!is_put) {
        for (std::size_t i = 0; i < arguments.size(); ++i) {
            const std::size_t at = slot_of_argument[i];
            if (by_reference[at] && arguments[i].byref_target != nullptr) {
                // A Variant takes a result of any type; a typed variable
                // gets it converted to its own.
                VARIANT& left = reference_copies[at];
                if (given_types[at] != VT_EMPTY && left.vt != given_types[at]) {
                    static_cast<void>(
                        VariantChangeType(&left, &left, 0, given_types[at]));
                }
                Value& target = *arguments[i].byref_target;
                if (arguments[i].typed_target) {
                    VARIANT own;
                    VariantInit(&own);
                    static_cast<void>(value_to_variant(target, own));
                    const VARTYPE type = own.vt;
                    VariantClear(&own);
                    if (left.vt != type &&
                        FAILED(VariantChangeType(&left, &left, 0, type))) {
                        fits = false;
                        continue;
                    }
                }
                Value updated = variant_to_value(left);
                if (const auto* const held =
                        std::get_if<ObjectInstance>(&target);
                    held != nullptr &&
                    std::holds_alternative<ObjectInstance>(updated) &&
                    same_object(*held, std::get<ObjectInstance>(updated))) {
                    continue;  // the variable keeps the interface it holds
                }
                const bool is_object =
                    std::holds_alternative<ObjectInstance>(updated) ||
                    std::holds_alternative<Nothing>(updated);
                if (arguments[i].declared_target &&
                    updated.index() != target.index() &&
                    (!is_object ||
                     std::holds_alternative<ArrayValue>(target))) {
                    fits = false;
                    continue;
                }
                if (auto* const text = std::get_if<std::string>(&updated);
                    text != nullptr && arguments[i].fixed_length != 0U) {
                    fit_to_units(*text, arguments[i].fixed_length);
                }
                target = std::move(updated);
            }
        }
    }
    outcome.ok = fits;
    if (!fits) {
        outcome.failure = failure_for(DISP_E_TYPEMISMATCH, EXCEPINFO{}, 0);
    }
    outcome.result = is_put ? Value{Empty{}} : variant_to_value(returned);
    cleanup();
    VariantClear(&returned);
    return outcome;
}

}  // namespace

std::optional<Value> Interpreter::com_create_object(const std::string& progid,
                                                    const std::size_t offset) {
    ensure_apartment();
    CLSID class_id{};
    const std::string served = served_clsid(progid);
    const auto wide = widen(served.empty() ? progid : served);
    HRESULT status = served.empty() ? CLSIDFromProgID(wide.c_str(), &class_id)
                                    : CLSIDFromString(wide.c_str(), &class_id);
    if (FAILED(status)) {
        // A class id written as {GUID} is accepted too.
        status = CLSIDFromString(wide.c_str(), &class_id);
    }
    IDispatch* dispatch = nullptr;
    if (SUCCEEDED(status)) {
        status = CoCreateInstance(
            class_id, nullptr, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER,
            IID_IDispatch, reinterpret_cast<void**>(&dispatch));
    }
    if (FAILED(status) || dispatch == nullptr) {
        static_cast<void>(raise_runtime(
            429, "ActiveX component can't create object", offset));
        return std::nullopt;
    }
    Value wrapped = wrap_dispatch(dispatch);
    dispatch->Release();
    return wrapped;
}

namespace {

// The error `GetObject(path)` raises when the name cannot be bound, as VB6
// measured it: a file that cannot be opened is 432, an unreachable machine
// 462, anything else the HRESULT itself with "Automation error" and the
// system's text for it on a second line.
std::pair<Integer, std::string> moniker_failure(const HRESULT status) {
    constexpr auto win32 = [](const unsigned long code) {
        return static_cast<HRESULT>(0x80070000UL | code);
    };
    if (status == MK_E_CANTOPENFILE || status == STG_E_FILENOTFOUND ||
        status == STG_E_PATHNOTFOUND || status == win32(ERROR_FILE_NOT_FOUND) ||
        status == win32(ERROR_PATH_NOT_FOUND)) {
        return {432,
                "File name or class name not found during Automation "
                "operation"};
    }
    if (status == win32(RPC_S_SERVER_UNAVAILABLE)) {
        return {462,
                "The remote server machine does not exist or is "
                "unavailable"};
    }
    std::string description = "Automation error";
    std::array<wchar_t, 512> text{};
    const DWORD length = FormatMessageW(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr,
        static_cast<DWORD>(status), 0, text.data(),
        static_cast<DWORD>(text.size()), nullptr);
    std::size_t kept = length;
    while (kept > 0U &&
           (text[kept - 1U] == L'\r' || text[kept - 1U] == L'\n')) {
        --kept;
    }
    if (kept > 0U) {
        description += "\n" + narrow(text.data(), kept) + " ";
    }
    return {static_cast<Integer>(status), description};
}

}  // namespace

std::optional<Value> Interpreter::com_get_object(const std::string& path,
                                                 const std::string& progid,
                                                 const std::size_t offset) {
    ensure_apartment();
    IDispatch* dispatch = nullptr;
    HRESULT status = E_FAIL;
    if (path.empty() && !progid.empty()) {
        CLSID class_id{};
        const auto wide = widen(progid);
        status = CLSIDFromProgID(wide.c_str(), &class_id);
        if (SUCCEEDED(status)) {
            IUnknown* unknown = nullptr;
            status = GetActiveObject(class_id, nullptr, &unknown);
            if (SUCCEEDED(status) && unknown != nullptr) {
                status = unknown->QueryInterface(
                    IID_IDispatch, reinterpret_cast<void**>(&dispatch));
                unknown->Release();
            }
        }
        if (FAILED(status)) {
            static_cast<void>(raise_runtime(
                429, "ActiveX component can't create object", offset));
            return std::nullopt;
        }
    } else if (!path.empty()) {
        const auto wide = widen(path);
        status = CoGetObject(wide.c_str(), nullptr, IID_IDispatch,
                             reinterpret_cast<void**>(&dispatch));
        if (FAILED(status) || dispatch == nullptr) {
            const auto [number, description] = moniker_failure(status);
            static_cast<void>(raise_runtime(number, description, offset));
            return std::nullopt;
        }
    } else {
        static_cast<void>(
            raise_runtime(5, "Invalid procedure call or argument", offset));
        return std::nullopt;
    }
    Value wrapped = wrap_dispatch(dispatch);
    dispatch->Release();
    return wrapped;
}

bool Interpreter::com_put_member(InstanceData& instance,
                                 const std::string& name,
                                 std::vector<CallArgument>& arguments,
                                 const Value& value, const std::size_t offset) {
    if (!execute_) {
        return true;
    }
    Value copy = value;
    const bool object = std::holds_alternative<ObjectInstance>(copy);
    auto outcome = invoke_member(
        instance, name, object ? DISPATCH_PROPERTYPUTREF : DISPATCH_PROPERTYPUT,
        arguments, &copy);
    if (!outcome.ok) {
        static_cast<void>(raise_runtime(outcome.failure.number,
                                        outcome.failure.description, offset));
        err_source_ = outcome.failure.source;
        return false;
    }
    if (com_event_failed_) {
        com_event_failed_ = false;
        return false;
    }
    return true;
}

// HKEY_CURRENT_USER values for SaveToolbar and RestoreToolbar.
bool wfc_registry_write(const std::string& key, const std::string& subkey,
                        const std::string& name, const std::string& data) {
    const std::wstring path = widen(key + "\\" + subkey);
    HKEY handle = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, nullptr, 0,
                        KEY_WRITE, nullptr, &handle,
                        nullptr) != ERROR_SUCCESS) {
        return false;
    }
    const std::wstring wide = widen(data);
    const std::wstring value_name = widen(name);
    const LONG status = RegSetValueExW(
        handle, value_name.c_str(), 0, REG_SZ,
        reinterpret_cast<const BYTE*>(wide.c_str()),
        static_cast<DWORD>((wide.size() + 1U) * sizeof(wchar_t)));
    RegCloseKey(handle);
    return status == ERROR_SUCCESS;
}

std::optional<std::string> wfc_registry_read(const std::string& key,
                                             const std::string& subkey,
                                             const std::string& name) {
    const std::wstring path = widen(key + "\\" + subkey);
    HKEY handle = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, KEY_READ, &handle) !=
        ERROR_SUCCESS) {
        return std::nullopt;
    }
    const std::wstring value_name = widen(name);
    wchar_t buffer[4096];
    DWORD size = sizeof(buffer);
    DWORD type = 0;
    const LONG status =
        RegQueryValueExW(handle, value_name.c_str(), nullptr, &type,
                         reinterpret_cast<BYTE*>(buffer), &size);
    RegCloseKey(handle);
    if (status != ERROR_SUCCESS || type != REG_SZ) {
        return std::nullopt;
    }
    return narrow(buffer, wcsnlen(buffer, size / sizeof(wchar_t)));
}

void wfc_registry_delete(const std::string& key) {
    const std::wstring path = widen(key);
    RegDeleteTreeW(HKEY_CURRENT_USER, path.c_str());
}

std::string Interpreter::com_progid_to_clsid(const std::string& progid) {
    ensure_apartment();
    CLSID class_id{};
    const auto wide = widen(progid);
    if (FAILED(CLSIDFromProgID(wide.c_str(), &class_id)) &&
        FAILED(CLSIDFromString(wide.c_str(), &class_id))) {
        return {};
    }
    wchar_t buffer[64];
    StringFromGUID2(class_id, buffer, 64);
    return narrow(buffer, wcslen(buffer));
}

Value Interpreter::com_wrap_unknown(void* unknown) {
    if (unknown == nullptr) {
        return Value{Nothing{}};
    }
    auto* const object = static_cast<IUnknown*>(unknown);
    IDispatch* dispatch = nullptr;
    Value wrapped{Nothing{}};
    if (SUCCEEDED(object->QueryInterface(
            IID_IDispatch, reinterpret_cast<void**>(&dispatch)))) {
        wrapped = wrap_dispatch(dispatch);
        dispatch->Release();
    }
    object->Release();
    return wrapped;
}

std::optional<Value> Interpreter::com_get_member(InstanceData& instance,
                                                 const std::string& name,
                                                 const std::size_t offset) {
    auto arguments = parse_call_argument_list();
    if (!arguments.has_value()) {
        return std::nullopt;
    }
    return com_get_member_with(instance, name, *arguments, offset);
}

std::optional<Value> Interpreter::com_get_member_with(
    InstanceData& instance, const std::string& name,
    std::vector<CallArgument>& arguments, const std::size_t offset) {
    if (!execute_) {
        return Value{Empty{}};
    }
    auto outcome =
        invoke_member(instance, name, DISPATCH_METHOD | DISPATCH_PROPERTYGET,
                      arguments, nullptr);
    if (!outcome.ok) {
        static_cast<void>(raise_runtime(outcome.failure.number,
                                        outcome.failure.description, offset));
        err_source_ = outcome.failure.source;
        err_help_file_ = outcome.failure.help_file;
        err_help_context_ = outcome.failure.help_context;
        return std::nullopt;
    }
    if (com_event_failed_) {
        com_event_failed_ = false;  // an event handler failed during the call
        return std::nullopt;
    }
    return std::move(outcome.result);
}

// CallByName on a COM object: the call type is the kind of the call as it is
// (a method is not found as a property), and the last argument of a Let or Set
// is the value. Of the error only the number is kept.
std::optional<Value> Interpreter::com_call_by_name(
    InstanceData& instance, const std::string& member, const int kind,
    std::vector<CallArgument>& arguments, const std::size_t offset) {
    const auto flags = static_cast<WORD>(kind);
    const bool puts =
        (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) != 0;
    InvokeOutcome outcome;
    if (puts && arguments.empty()) {
        std::vector<DISPID> ids;
        HRESULT status = S_OK;
        ensure_apartment();
        outcome.failure =
            failure_for(ids_for(*instance.com, member, arguments, ids, status)
                            ? DISP_E_NONAMEDARGS
                            : status,
                        EXCEPINFO{}, 0);
    } else if (puts) {
        const Value assigned = std::move(arguments.back().value);
        arguments.pop_back();
        outcome = invoke_member(instance, member, flags, arguments, &assigned);
    } else {
        outcome = invoke_member(instance, member, flags, arguments, nullptr);
    }
    if (!outcome.ok) {
        const Integer number = automation_error_number(outcome.failure.number);
        static_cast<void>(
            raise_runtime(number, runtime_error_message(number), offset));
        return std::nullopt;
    }
    if (com_event_failed_) {
        com_event_failed_ = false;
        return std::nullopt;
    }
    return std::move(outcome.result);
}

void Interpreter::com_default_value(Value& value) {
    for (int depth = 0; depth < 4; ++depth) {
        const auto* holder = std::get_if<ObjectInstance>(&value);
        if (holder == nullptr || holder->data == nullptr ||
            holder->data->com == nullptr) {
            return;
        }
        std::vector<CallArgument> none;
        // Keep the object alive across the call.
        const auto keep = holder->data;
        auto outcome = invoke_member(*keep, std::string{}, DISPATCH_PROPERTYGET,
                                     none, nullptr);
        if (!outcome.ok) {
            return;  // no default property: the object stays as it is
        }
        value = std::move(outcome.result);
    }
}

// What a Let takes from a COM object: its default member (let_value).
bool Interpreter::com_let_value(Value& value, const std::size_t offset) {
    const auto keep = std::get<ObjectInstance>(value).data;
    std::vector<CallArgument> none;
    auto outcome = invoke_member(*keep, std::string{}, DISPATCH_PROPERTYGET,
                                 none, nullptr);
    if (!outcome.ok) {
        // A default member that needs an index is the wrong number of
        // arguments here, not a missing one.
        if (outcome.failure.number == 449) {
            return raise_runtime(450, vb_error_description(450), offset);
        }
        return raise_runtime(outcome.failure.number,
                             outcome.failure.description, offset);
    }
    value = std::move(outcome.result);
    com_default_value(value);
    return true;
}

std::optional<Value> Interpreter::com_default_member(InstanceData& instance,
                                                     const std::size_t offset) {
    return com_get_member(instance, std::string{}, offset);
}

bool Interpreter::com_member_statement(
    const Value& base, const std::string& name, const std::size_t member_offset,
    const std::optional<std::string>& bang_key) {
    InstanceData& instance = *std::get<ObjectInstance>(base).data;
    skip_horizontal_whitespace();
    std::vector<CallArgument> arguments;
    bool parenthesized = false;
    if (bang_key.has_value()) {
        arguments.push_back(CallArgument{Value{*bang_key}, nullptr, false, {}});
        parenthesized = true;
    } else if (!at_end() && current() == '(' &&
               !paren_opens_argument(offset_, true)) {
        auto parsed = parse_call_argument_list();
        if (!parsed.has_value()) {
            return false;
        }
        arguments = std::move(*parsed);
        parenthesized = true;
        skip_horizontal_whitespace();
    }
    const auto report = [&](const InvokeOutcome& outcome) {
        static_cast<void>(raise_runtime(outcome.failure.number,
                                        outcome.failure.description,
                                        member_offset));
        err_source_ = outcome.failure.source;
        err_help_file_ = outcome.failure.help_file;
        err_help_context_ = outcome.failure.help_context;
        return false;
    };
    // `obj.Child.Member = x` / `obj.Items(1).Name = x`: read, then continue
    // the statement against the result.
    if (!at_end() && current() == '.') {
        Value child{Nothing{}};
        if (execute_) {
            auto outcome = invoke_member(instance, name,
                                         DISPATCH_METHOD | DISPATCH_PROPERTYGET,
                                         arguments, nullptr);
            if (!outcome.ok) {
                return report(outcome);
            }
            if (com_event_failed_) {
                com_event_failed_ = false;
                return false;
            }
            child = std::move(outcome.result);
        }
        const std::string temp_name =
            "wfcchain" + std::to_string(chain_counter_++);
        current_scope().variables.insert_or_assign(
            temp_name, std::holds_alternative<ObjectInstance>(child)
                           ? child
                           : Value{Nothing{}});
        const bool chained_ok =
            parse_assignment_or_array_element(temp_name, '\0');
        current_scope().variables.erase(temp_name);
        return chained_ok;
    }
    if (!at_end() && current() == '=') {
        advance();
        skip_horizontal_whitespace();
        auto value = parse_expression();
        if (!value.has_value()) {
            return false;
        }
        if (!execute_) {
            return true;
        }
        // An object on the right of a plain `=` is a Let of its default value
        // in VB6; a property that takes an object needs `Set`.
        auto outcome = invoke_member(instance, name, DISPATCH_PROPERTYPUT,
                                     arguments, &*value);
        if (!outcome.ok) {
            return report(outcome);
        }
        if (com_event_failed_) {
            com_event_failed_ = false;
            return false;
        }
        return true;
    }
    // A method call statement: `obj.Method`, `obj.Method(args)` or
    // `obj.Method arg, arg`.
    if (!parenthesized && !at_statement_end()) {
        bare_call_arguments_ = true;
        auto parsed = parse_call_argument_list();
        bare_call_arguments_ = false;
        if (!parsed.has_value()) {
            return false;
        }
        arguments = std::move(*parsed);
    }
    if (!execute_) {
        return true;
    }
    auto outcome =
        invoke_member(instance, name, DISPATCH_METHOD | DISPATCH_PROPERTYGET,
                      arguments, nullptr);
    if (!outcome.ok) {
        return report(outcome);
    }
    if (com_event_failed_) {
        com_event_failed_ = false;
        return false;
    }
    return true;
}

bool Interpreter::com_set_member(const Value& base, const std::string& name,
                                 const std::size_t member_offset) {
    InstanceData& instance = *std::get<ObjectInstance>(base).data;
    skip_horizontal_whitespace();
    std::vector<CallArgument> arguments;
    if (!at_end() && current() == '(') {
        auto parsed = parse_call_argument_list();
        if (!parsed.has_value()) {
            return false;
        }
        arguments = std::move(*parsed);
        skip_horizontal_whitespace();
    }
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    auto value = parse_expression();
    if (!value.has_value()) {
        return false;
    }
    if (!execute_) {
        return true;
    }
    auto outcome = invoke_member(instance, name, DISPATCH_PROPERTYPUTREF,
                                 arguments, &*value);
    if (!outcome.ok) {
        static_cast<void>(raise_runtime(outcome.failure.number,
                                        outcome.failure.description,
                                        member_offset));
        err_source_ = outcome.failure.source;
        return false;
    }
    if (com_event_failed_) {
        com_event_failed_ = false;
        return false;
    }
    return true;
}

std::optional<ArrayValue> Interpreter::com_enumerate(InstanceData& instance,
                                                     const std::size_t offset) {
    ensure_apartment();
    std::vector<CallArgument> none;
    VARIANT returned;
    VariantInit(&returned);
    DISPPARAMS params{};
    EXCEPINFO exception{};
    UINT bad_argument = 0;
    const HRESULT status = invoke_dispid(
        *instance.com, DISPID_NEWENUM, DISPATCH_METHOD | DISPATCH_PROPERTYGET,
        params, &returned, exception, bad_argument);
    if (FAILED(status)) {
        const auto failure = failure_for(
            status == DISP_E_MEMBERNOTFOUND ? DISP_E_TYPEMISMATCH : status,
            exception, bad_argument);
        static_cast<void>(
            raise_runtime(failure.number, "Object not a collection", offset));
        return std::nullopt;
    }
    IEnumVARIANT* enumerator = nullptr;
    if (returned.vt == VT_UNKNOWN && returned.punkVal != nullptr) {
        returned.punkVal->QueryInterface(IID_IEnumVARIANT,
                                         reinterpret_cast<void**>(&enumerator));
    } else if (returned.vt == VT_DISPATCH && returned.pdispVal != nullptr) {
        returned.pdispVal->QueryInterface(
            IID_IEnumVARIANT, reinterpret_cast<void**>(&enumerator));
    }
    VariantClear(&returned);
    if (enumerator == nullptr) {
        static_cast<void>(
            raise_runtime(438, "Object not a collection", offset));
        return std::nullopt;
    }
    ArrayValue result{};
    result.is_variant_element = true;
    result.element_type_index = Value{Empty{}}.index();
    while (true) {
        VARIANT element;
        VariantInit(&element);
        ULONG fetched = 0;
        const HRESULT next = enumerator->Next(1, &element, &fetched);
        if (next != S_OK || fetched == 0) {
            VariantClear(&element);
            break;
        }
        result.elements.push_back(variant_to_value(element));
        VariantClear(&element);
    }
    enumerator->Release();
    return result;
}

std::string Interpreter::com_type_name(InstanceData& instance) {
    ensure_apartment();
    ITypeInfo* info = nullptr;
    // The coclass name when the server publishes one (as VB reports
    // `FileSystemObject`), else the dispatch interface's own name.
    IProvideClassInfo* provider = nullptr;
    if (SUCCEEDED(dispatch_of(*instance.com)
                      ->QueryInterface(__uuidof(IProvideClassInfo),
                                       reinterpret_cast<void**>(&provider))) &&
        provider != nullptr) {
        provider->GetClassInfo(&info);
        provider->Release();
    }
    IDispatch* standard = nullptr;
    if (info == nullptr &&
        SUCCEEDED(dispatch_of(*instance.com)
                      ->QueryInterface(IID_IDispatch,
                                       reinterpret_cast<void**>(&standard))) &&
        standard != nullptr) {
        standard->GetTypeInfo(0, LOCALE_USER_DEFAULT, &info);
        standard->Release();
    }
    std::string name = "Object";
    if (info != nullptr) {
        BSTR type_name = nullptr;
        if (SUCCEEDED(info->GetDocumentation(MEMBERID_NIL, &type_name, nullptr,
                                             nullptr, nullptr)) &&
            type_name != nullptr) {
            name = narrow(type_name);
        }
        SysFreeString(type_name);
        info->Release();
    }
    return name;
}

namespace {

// The type library a reference of the project names
// ("{id}#major.minor#path"), or null when it cannot be loaded.
[[nodiscard]] ITypeLib* referenced_library(const std::string& spec) {
    const auto first = spec.find('#');
    const auto second =
        first == std::string::npos ? first : spec.find('#', first + 1U);
    if (second == std::string::npos) {
        return nullptr;
    }
    GUID library_id{};
    const auto guid_text = widen(spec.substr(0, first));
    if (FAILED(CLSIDFromString(guid_text.c_str(), &library_id))) {
        return nullptr;
    }
    const std::string version = spec.substr(first + 1U, second - first - 1U);
    const auto dot = version.find('.');
    const WORD major = static_cast<WORD>(std::atoi(version.c_str()));
    const WORD minor =
        dot == std::string::npos
            ? WORD{0}
            : static_cast<WORD>(std::atoi(version.c_str() + dot + 1U));
    const std::string path = spec.substr(second + 1U);
    ITypeLib* library = nullptr;
    if (FAILED(LoadRegTypeLib(library_id, major, minor, 0, &library)) &&
        FAILED(LoadRegTypeLib(library_id, major, 0, 0, &library))) {
        library = nullptr;
        if (!path.empty()) {
            const auto wide_path = widen(path);
            if (FAILED(
                    LoadTypeLibEx(wide_path.c_str(), REGKIND_NONE, &library))) {
                library = nullptr;
            }
        }
    }
    return library;
}

// The identifiers of a text, in lower case.
void collect_words(const std::string_view text, std::set<std::string>& words) {
    std::string word;
    for (const char c : text) {
        if (is_identifier_part(c)) {
            word.push_back(ascii_lower(c));
        } else if (!word.empty()) {
            words.insert(std::move(word));
            word.clear();
        }
    }
    if (!word.empty()) {
        words.insert(std::move(word));
    }
}

[[nodiscard]] std::string lowered(std::string text) {
    for (auto& c : text) {
        c = ascii_lower(c);
    }
    return text;
}

// Whether the runtime has a type of a type library itself: the common controls
// (ADR-0006), and the font and picture objects of stdole (as without the
// reference), which also have their IFont and IPicture members.
[[nodiscard]] bool runtime_has_type(const std::string& library,
                                    const std::string& type) {
    return library == "mscomctllib" ||
           (library == "stdole" &&
            (type == "stdfont" || type == "font" || type == "ifont" ||
             type == "ifontdisp" || type == "stdpicture" || type == "picture" ||
             type == "ipicture" || type == "ipicturedisp"));
}

[[nodiscard]] std::string name_of_library(ITypeLib& library) {
    BSTR name = nullptr;
    library.GetDocumentation(-1, &name, nullptr, nullptr, nullptr);
    std::string key = lowered(narrow(name));
    SysFreeString(name);
    return key;
}

// The interface that variables of a type of a type library hold: the type
// itself, or the default interface of a coclass. Null when there is nothing to
// ask an object for (`IUnknown`, `IDispatch`).
[[nodiscard]] std::shared_ptr<const ComInterface> interface_behind(
    ITypeInfo* const type, const TYPEATTR& attributes) {
    type->AddRef();
    std::shared_ptr<ITypeInfo> info(type,
                                    [](ITypeInfo* item) { item->Release(); });
    if (attributes.typekind == TKIND_COCLASS) {
        ITypeInfo* chosen = nullptr;
        for (WORD i = 0; i < attributes.cImplTypes; ++i) {
            int flags = 0;
            HREFTYPE reference = 0;
            if (FAILED(type->GetImplTypeFlags(i, &flags)) ||
                (flags & IMPLTYPEFLAG_FSOURCE) != 0 ||
                (chosen != nullptr && (flags & IMPLTYPEFLAG_FDEFAULT) == 0)) {
                continue;
            }
            // The first one stands in when none is marked as the default.
            ITypeInfo* candidate = nullptr;
            if (SUCCEEDED(type->GetRefTypeOfImplType(i, &reference)) &&
                SUCCEEDED(type->GetRefTypeInfo(reference, &candidate)) &&
                candidate != nullptr) {
                if (chosen != nullptr) {
                    chosen->Release();
                }
                chosen = candidate;
                if ((flags & IMPLTYPEFLAG_FDEFAULT) != 0) {
                    break;
                }
            }
        }
        if (chosen == nullptr) {
            return nullptr;
        }
        info.reset(chosen, [](ITypeInfo* item) { item->Release(); });
    }
    TYPEATTR* found = nullptr;
    if (FAILED(info->GetTypeAttr(&found)) || found == nullptr) {
        return nullptr;
    }
    auto made = std::make_shared<ComInterface>();
    made->id = interface_id_of(found->guid);
    const bool dual = (found->wTypeFlags & TYPEFLAG_FDUAL) != 0;
    made->dispatch = found->typekind == TKIND_DISPATCH || dual ||
                     (found->wTypeFlags & TYPEFLAG_FDISPATCHABLE) != 0;
    made->dispatch_only = found->typekind == TKIND_DISPATCH && !dual;
    const bool useful = (found->typekind == TKIND_DISPATCH ||
                         found->typekind == TKIND_INTERFACE) &&
                        found->guid != IID_NULL &&
                        found->guid != IID_IUnknown &&
                        found->guid != IID_IDispatch;
    info->ReleaseTypeAttr(found);
    if (!useful) {
        return nullptr;
    }
    made->info = std::move(info);
    return made;
}

}  // namespace

bool Interpreter::com_cast(Value& value, const std::string& class_name) const {
    const auto* const holder = std::get_if<ObjectInstance>(&value);
    if (class_name.empty() || holder == nullptr || holder->data == nullptr ||
        holder->data->com == nullptr) {
        return true;
    }
    const auto declared = class_definitions_.find(class_name);
    if (declared == class_definitions_.end() ||
        declared->second.com_interface == nullptr) {
        return true;
    }
    const ComInterface& wanted = *declared->second.com_interface;
    const auto keep = holder->data;
    ComObject& object = *keep->com;
    const bool is_default = object.interface_id == ComInterfaceId{};
    if (wanted.id ==
        (is_default ? default_interface(object) : object.interface_id)) {
        return true;
    }
    if (auto existing = live_wrapper(object.identity, wanted.id)) {
        value = Value{ObjectInstance{std::move(existing)}};
        return true;
    }
    ensure_apartment();
    auto* const pointer = dispatch_of(object);
    void* asked = nullptr;
    if (FAILED(pointer->QueryInterface(guid_of_interface(wanted.id), &asked)) ||
        asked == nullptr) {
        return false;
    }
    auto* const reference = static_cast<IUnknown*>(asked);
    if (!is_default) {
        // Back to the default interface: its own wrapper stands for it.
        IDispatch* standard = nullptr;
        if (SUCCEEDED(pointer->QueryInterface(
                IID_IDispatch, reinterpret_cast<void**>(&standard))) &&
            standard != nullptr) {
            const bool found = dispatch_interface(standard) == wanted.id;
            if (found) {
                reference->Release();
                value = wrap_dispatch(standard);
            }
            standard->Release();
            if (found) {
                return true;
            }
        }
    }
    // The pointer's own `IDispatch` stands for a dual interface when it says
    // so; otherwise the type information calls the members, as Visual Basic
    // does. A dispinterface has nothing but its `IDispatch`.
    const bool own =
        wanted.dispatch_only ||
        (wanted.dispatch &&
         dispatch_interface(static_cast<IDispatch*>(asked)) == wanted.id);
    auto made = new_wrapper(asked, object.identity, wanted.id);
    made->com->unknown = !wanted.dispatch;
    if (!own) {
        made->com->interface_info = wanted.info;
    }
    value = Value{ObjectInstance{std::move(made)}};
    return true;
}

bool Interpreter::com_has_interface(const InstanceData& instance,
                                    const std::string& class_name) const {
    const auto declared = class_definitions_.find(class_name);
    if (instance.com == nullptr || declared == class_definitions_.end() ||
        declared->second.com_interface == nullptr) {
        return true;
    }
    IUnknown* found = nullptr;
    if (FAILED(dispatch_of(*instance.com)
                   ->QueryInterface(
                       guid_of_interface(declared->second.com_interface->id),
                       reinterpret_cast<void**>(&found))) ||
        found == nullptr) {
        return false;
    }
    found->Release();
    return true;
}

void Interpreter::register_type_libraries() {
    if (type_libraries_.empty()) {
        return;
    }
    ensure_apartment();
    // Identifiers the program mentions: only those classes and constants are
    // imported from a (possibly huge) library.
    std::set<std::string> mentioned;
    const auto collect = [&](const std::string_view text) {
        collect_words(text, mentioned);
    };
    collect(source_);
    collect(native_scan_text_);  // the compiled program's own text
    std::set<std::string> user_classes;
    for (const auto& module : class_sources_) {
        collect(module.source);
        collect(module.form_description);  // ActiveX controls named by a form
        user_classes.insert(lowered(module.name));
    }
    for (const auto& spec : type_libraries_) {
        ITypeLib* const library = referenced_library(spec);
        if (library == nullptr) {
            continue;
        }
        const std::string library_key = name_of_library(*library);
        if (library_key == "mscomctllib") {
            // The common controls are implemented natively (ADR-0006).
            library->Release();
            continue;
        }
        if (!library_key.empty()) {
            type_library_names_.insert(library_key);
        }
        const UINT count = library->GetTypeInfoCount();
        for (UINT index = 0; index < count; ++index) {
            ITypeInfo* info = nullptr;
            if (FAILED(library->GetTypeInfo(index, &info)) || info == nullptr) {
                continue;
            }
            TYPEATTR* attributes = nullptr;
            BSTR type_name = nullptr;
            library->GetDocumentation(static_cast<int>(index), &type_name,
                                      nullptr, nullptr, nullptr);
            const std::string name = narrow(type_name);
            SysFreeString(type_name);
            const std::string key = lowered(name);
            if (SUCCEEDED(info->GetTypeAttr(&attributes)) &&
                attributes != nullptr) {
                const auto kind = attributes->typekind;
                if ((kind == TKIND_COCLASS || kind == TKIND_INTERFACE ||
                     kind == TKIND_DISPATCH) &&
                    mentioned.contains(key) &&
                    !runtime_has_type(library_key, key)) {
                    ClassDef proxy;
                    proxy.display_name = name;
                    proxy.com_proxy = true;
                    proxy.com_interface = interface_behind(info, *attributes);
                    if (kind == TKIND_COCLASS) {
                        wchar_t buffer[64];
                        StringFromGUID2(attributes->guid, buffer, 64);
                        proxy.com_clsid = narrow(buffer, wcslen(buffer));
                    }
                    if (!library_key.empty()) {
                        class_definitions_.try_emplace(library_key + "." + key,
                                                       proxy);
                    }
                    // A class of the program (or a built-in) keeps its name.
                    if (!user_classes.contains(key)) {
                        class_definitions_.try_emplace(key, proxy);
                    }
                } else if (kind == TKIND_ENUM || kind == TKIND_MODULE) {
                    for (WORD v = 0; v < attributes->cVars; ++v) {
                        VARDESC* variable = nullptr;
                        if (FAILED(info->GetVarDesc(v, &variable)) ||
                            variable == nullptr) {
                            continue;
                        }
                        if (variable->varkind == VAR_CONST &&
                            variable->lpvarValue != nullptr) {
                            BSTR member_name = nullptr;
                            UINT names = 0;
                            info->GetNames(variable->memid, &member_name, 1,
                                           &names);
                            const std::string member_key =
                                lowered(narrow(member_name));
                            SysFreeString(member_name);
                            if (mentioned.contains(member_key) &&
                                !vba_constant_value(member_key).has_value()) {
                                const Value constant =
                                    variant_to_value(*variable->lpvarValue);
                                if (std::holds_alternative<Integer>(constant) ||
                                    std::holds_alternative<Int16>(constant) ||
                                    std::holds_alternative<double>(constant) ||
                                    std::holds_alternative<std::string>(
                                        constant)) {
                                    global_class_constants_.try_emplace(
                                        member_key, constant);
                                }
                            }
                        }
                        info->ReleaseVarDesc(variable);
                    }
                }
                info->ReleaseTypeAttr(attributes);
            }
            info->Release();
        }
        library->Release();
    }
}

std::set<std::string> type_library_classes(
    const std::vector<std::string>& libraries, const std::string& text) {
    std::set<std::string> mentioned;
    collect_words(text, mentioned);
    std::set<std::string> classes;
    if (!libraries.empty()) {
        ensure_apartment();
    }
    for (const auto& spec : libraries) {
        ITypeLib* const library = referenced_library(spec);
        if (library == nullptr) {
            continue;
        }
        const std::string library_key = name_of_library(*library);
        const UINT count = library->GetTypeInfoCount();
        for (UINT index = 0; index < count; ++index) {
            TYPEKIND kind = TKIND_MAX;
            BSTR type_name = nullptr;
            if (FAILED(library->GetTypeInfoType(index, &kind)) ||
                (kind != TKIND_COCLASS && kind != TKIND_INTERFACE &&
                 kind != TKIND_DISPATCH) ||
                FAILED(library->GetDocumentation(static_cast<int>(index),
                                                 &type_name, nullptr, nullptr,
                                                 nullptr))) {
                continue;
            }
            const std::string key = lowered(narrow(type_name));
            SysFreeString(type_name);
            if (mentioned.contains(key) &&
                !runtime_has_type(library_key, key)) {
                classes.insert(key);
            }
        }
        library->Release();
    }
    return classes;
}

std::vector<std::pair<std::string, std::string>> type_library_constants(
    const std::vector<std::string>& libraries, const std::string& text) {
    std::set<std::string> mentioned;
    collect_words(text, mentioned);
    std::vector<std::pair<std::string, std::string>> result;
    std::set<std::string> seen;
    if (!libraries.empty()) {
        ensure_apartment();
    }
    for (const auto& spec : libraries) {
        ITypeLib* const library = referenced_library(spec);
        if (library == nullptr) {
            continue;
        }
        const UINT count = library->GetTypeInfoCount();
        for (UINT index = 0; index < count; ++index) {
            ITypeInfo* info = nullptr;
            if (FAILED(library->GetTypeInfo(index, &info)) || info == nullptr) {
                continue;
            }
            TYPEATTR* attributes = nullptr;
            if (SUCCEEDED(info->GetTypeAttr(&attributes)) &&
                attributes != nullptr) {
                if (attributes->typekind == TKIND_ENUM ||
                    attributes->typekind == TKIND_MODULE) {
                    for (WORD v = 0; v < attributes->cVars; ++v) {
                        VARDESC* variable = nullptr;
                        if (FAILED(info->GetVarDesc(v, &variable)) ||
                            variable == nullptr) {
                            continue;
                        }
                        if (variable->varkind == VAR_CONST &&
                            variable->lpvarValue != nullptr) {
                            BSTR member_name = nullptr;
                            UINT names = 0;
                            info->GetNames(variable->memid, &member_name, 1,
                                           &names);
                            std::string key = narrow(member_name);
                            SysFreeString(member_name);
                            for (auto& c : key) {
                                c = ascii_lower(c);
                            }
                            if (mentioned.contains(key) &&
                                !seen.contains(key) &&
                                !vba_constant_value(key).has_value()) {
                                const Value constant =
                                    variant_to_value(*variable->lpvarValue);
                                if (const auto* number =
                                        std::get_if<Integer>(&constant)) {
                                    result.emplace_back(
                                        key, std::to_string(*number));
                                    seen.insert(key);
                                } else if (const auto* short_number =
                                               std::get_if<Int16>(&constant)) {
                                    result.emplace_back(
                                        key, std::to_string(*short_number));
                                    seen.insert(key);
                                }
                            }
                        }
                        info->ReleaseVarDesc(variable);
                    }
                }
                info->ReleaseTypeAttr(attributes);
            }
            info->Release();
        }
        library->Release();
    }
    return result;
}

namespace {

// The outgoing-interface sink a COM object calls to raise an event. Events
// are delivered on the interpreter thread, while a COM call is in progress or
// while `DoEvents` pumps messages.
class ComEventSink final : public ComEventSinkBase {
public:
    ComEventSink(Interpreter* interpreter, std::weak_ptr<InstanceData> source,
                 const IID& source_iid, ITypeInfo* events)
        : interpreter_(interpreter),
          source_(std::move(source)),
          iid_(source_iid),
          events_(events),
          program_(g_program) {
        if (events_ != nullptr) {
            events_->AddRef();
        }
    }
    ~ComEventSink() {
        if (events_ != nullptr) {
            events_->Release();
        }
    }
    void detach() noexcept override { interpreter_ = nullptr; }

    STDMETHODIMP QueryInterface(REFIID requested, void** result) override {
        if (requested == IID_IUnknown || requested == IID_IDispatch ||
            requested == iid_) {
            *result = static_cast<IDispatch*>(this);
            AddRef();
            return S_OK;
        }
        *result = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return ++references_; }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG remaining = --references_;
        if (remaining == 0) {
            delete this;
        }
        return remaining;
    }
    STDMETHODIMP GetTypeInfoCount(UINT* count) override {
        *count = 0;
        return S_OK;
    }
    STDMETHODIMP GetTypeInfo(UINT, LCID, ITypeInfo**) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP GetIDsOfNames(REFIID, LPOLESTR*, UINT, LCID,
                               DISPID*) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP Invoke(DISPID member, REFIID, LCID, WORD, DISPPARAMS* params,
                        VARIANT*, EXCEPINFO*, UINT*) override {
        auto source = source_.lock();
        if (source == nullptr || interpreter_ == nullptr ||
            events_ == nullptr) {
            return S_OK;
        }
        const ProgramScope scope(program_);
        // The event and its parameters.
        std::array<BSTR, 33> spelled{};
        UINT names = 0;
        if (FAILED(events_->GetNames(member, spelled.data(),
                                     static_cast<UINT>(spelled.size()),
                                     &names)) ||
            names == 0U || spelled[0] == nullptr) {
            return S_OK;
        }
        std::vector<std::string> labels;
        for (UINT i = 0; i < names; ++i) {
            labels.push_back(narrow(spelled[i]));
            SysFreeString(spelled[i]);
        }
        std::string name = labels.front();
        for (auto& c : name) {
            c = ascii_lower(c);
        }
        const UINT count = params != nullptr ? params->cArgs : 0U;
        // rgvarg is in reverse order; named arguments are not used by events.
        std::vector<Value> storage(count);
        std::vector<CallArgument> arguments;
        arguments.reserve(count);
        for (UINT i = 0; i < count; ++i) {
            const VARIANT& raw = params->rgvarg[count - 1U - i];
            storage[i] = variant_to_value(raw);
        }
        for (UINT i = 0; i < count; ++i) {
            const VARIANT& raw = params->rgvarg[count - 1U - i];
            const bool by_reference = (raw.vt & VT_BYREF) != 0;
            arguments.push_back(CallArgument{
                storage[i], by_reference ? &storage[i] : nullptr, false, {}});
        }
        interpreter_->deliver_com_event(*source, name, labels, arguments);
        // Write ByRef results back to the server's variables.
        for (UINT i = 0; i < count; ++i) {
            VARIANT& raw = params->rgvarg[count - 1U - i];
            if ((raw.vt & VT_BYREF) == 0 || raw.pvarVal == nullptr) {
                continue;
            }
            const Value& updated = storage[i];
            switch (raw.vt & VT_TYPEMASK) {
                case VT_BOOL:
                    if (const auto* flag = std::get_if<bool>(&updated)) {
                        *raw.pboolVal = *flag ? VARIANT_TRUE : VARIANT_FALSE;
                    }
                    break;
                case VT_I2:
                    if (const auto* number = std::get_if<Int16>(&updated)) {
                        *raw.piVal = *number;
                    }
                    break;
                case VT_I4:
                    if (const auto* number = std::get_if<Integer>(&updated)) {
                        *raw.plVal = *number;
                    }
                    break;
                case VT_R8:
                    if (const auto* number = std::get_if<double>(&updated)) {
                        *raw.pdblVal = *number;
                    }
                    break;
                case VT_VARIANT: {
                    VARIANT replacement;
                    if (value_to_variant(updated, replacement)) {
                        VariantClear(raw.pvarVal);
                        *raw.pvarVal = replacement;
                    }
                    break;
                }
                default:
                    break;
            }
        }
        return S_OK;
    }

private:
    std::atomic<ULONG> references_{1};
    Interpreter* interpreter_;
    std::weak_ptr<InstanceData> source_;
    IID iid_;
    ITypeInfo* events_;
    ProgramContext* program_;  // the one that listens
};

}  // namespace

bool Interpreter::com_connect_events(InstanceData& instance) {
    ComObject& object = *instance.com;
    if (object.connection_point != nullptr) {
        return true;
    }
    ensure_apartment();
    auto* const dispatch = dispatch_of(object);
    IConnectionPointContainer* container = nullptr;
    if (FAILED(
            dispatch->QueryInterface(IID_IConnectionPointContainer,
                                     reinterpret_cast<void**>(&container))) ||
        container == nullptr) {
        return false;
    }
    // The default outgoing interface and its type information.
    IID source_iid{};
    bool have_iid = false;
    ITypeInfo* events_info = nullptr;
    IProvideClassInfo2* provider2 = nullptr;
    if (SUCCEEDED(
            dispatch->QueryInterface(__uuidof(IProvideClassInfo2),
                                     reinterpret_cast<void**>(&provider2))) &&
        provider2 != nullptr) {
        have_iid = SUCCEEDED(
            provider2->GetGUID(GUIDKIND_DEFAULT_SOURCE_DISP_IID, &source_iid));
        provider2->Release();
    }
    ITypeInfo* class_info = nullptr;
    IProvideClassInfo* provider = nullptr;
    if (SUCCEEDED(
            dispatch->QueryInterface(__uuidof(IProvideClassInfo),
                                     reinterpret_cast<void**>(&provider))) &&
        provider != nullptr) {
        provider->GetClassInfo(&class_info);
        provider->Release();
    }
    if (class_info != nullptr) {
        TYPEATTR* attributes = nullptr;
        if (SUCCEEDED(class_info->GetTypeAttr(&attributes)) &&
            attributes != nullptr) {
            for (WORD i = 0; i < attributes->cImplTypes; ++i) {
                int flags = 0;
                class_info->GetImplTypeFlags(i, &flags);
                if ((flags & IMPLTYPEFLAG_FSOURCE) == 0 ||
                    (flags & IMPLTYPEFLAG_FDEFAULT) == 0) {
                    continue;
                }
                HREFTYPE reference = 0;
                ITypeInfo* candidate = nullptr;
                if (SUCCEEDED(
                        class_info->GetRefTypeOfImplType(i, &reference)) &&
                    SUCCEEDED(
                        class_info->GetRefTypeInfo(reference, &candidate))) {
                    TYPEATTR* source_attributes = nullptr;
                    if (SUCCEEDED(candidate->GetTypeAttr(&source_attributes))) {
                        if (!have_iid) {
                            source_iid = source_attributes->guid;
                            have_iid = true;
                        }
                        candidate->ReleaseTypeAttr(source_attributes);
                    }
                    events_info = candidate;
                }
                break;
            }
            class_info->ReleaseTypeAttr(attributes);
        }
        if (events_info == nullptr && have_iid) {
            ITypeLib* library = nullptr;
            UINT index = 0;
            if (SUCCEEDED(class_info->GetContainingTypeLib(&library, &index)) &&
                library != nullptr) {
                library->GetTypeInfoOfGuid(source_iid, &events_info);
                library->Release();
            }
        }
        class_info->Release();
    }
    bool connected = false;
    if (have_iid && events_info != nullptr) {
        IConnectionPoint* point = nullptr;
        if (SUCCEEDED(container->FindConnectionPoint(source_iid, &point)) &&
            point != nullptr) {
            auto* const sink = new ComEventSink(this, instance.weak_from_this(),
                                                source_iid, events_info);
            DWORD cookie = 0;
            if (SUCCEEDED(point->Advise(sink, &cookie))) {
                object.connection_point = point;
                object.event_sink = sink;
                object.event_cookie = cookie;
                connected = true;
            } else {
                sink->detach();
                sink->Release();
                point->Release();
            }
        }
    }
    if (events_info != nullptr) {
        events_info->Release();
    }
    container->Release();
    return connected;
}

void Interpreter::com_pump_messages() {
    MSG message;
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

// ----- COM server: WFC classes served to other COM clients (ADR-0004) -------

// The type information of a served class (ITypeInfo of its interface, of its
// event interface and of the coclass) and the DISPIDs they assign.
struct ServedTypes {
    ITypeInfo* class_info{nullptr};
    ITypeInfo* interface_info{nullptr};
    ITypeInfo* events_info{nullptr};
    GUID interface_iid{};
    GUID events_iid{};
    std::map<std::string, DISPID> member_ids;  // lower-case name -> DISPID
    std::map<std::string, DISPID> event_ids;
};

std::map<std::string, ServedTypes>& served_types() {
    static std::map<std::string, ServedTypes> types;
    return types;
}

struct ComServerSupport {
    static bool build_typelib(Interpreter& in,
                              const std::vector<wfc::ServedClass>& served,
                              const std::string& project,
                              const std::string& path);
    // Whether `name` is a public member of the object's class.
    static bool has_member(Interpreter& in,
                           const std::shared_ptr<InstanceData>& data,
                           const std::string& name) {
        const auto found = in.class_definitions_.find(data->class_name);
        if (found == in.class_definitions_.end()) {
            return false;
        }
        const ClassDef& definition = found->second;
        if (name.empty()) {
            return !definition.default_member.empty();
        }
        if (definition.methods.contains(name) ||
            definition.property_get.contains(name) ||
            definition.property_let.contains(name) ||
            definition.property_set.contains(name)) {
            return true;
        }
        const auto field = definition.fields.find(name);
        return field != definition.fields.end() && !field->second.is_private;
    }

    // Calls a member; `kind` is the call type, 4 for any assignment, whose
    // value is the last argument. On failure fills the
    // VB error number and description and clears the interpreter's error.
    static bool call(Interpreter& in, const std::shared_ptr<InstanceData>& data,
                     const std::string& name, const int kind,
                     const std::vector<Value>& arguments, Value& result,
                     long& number, std::string& description) {
        std::vector<CallArgument> call_arguments;
        for (const auto& argument : arguments) {
            call_arguments.push_back(CallArgument{argument, nullptr});
        }
        const bool puts = kind == kCallLet && !call_arguments.empty();
        Value assigned{Empty{}};
        if (puts) {
            assigned = std::move(call_arguments.back().value);
            call_arguments.pop_back();
        }
        const auto saved_offset = in.offset_;
        const bool saved_execute = in.execute_;
        in.execute_ = true;
        auto value = in.late_member(
            Value{ObjectInstance{data}}, name,
            puts ? in.late_put_kind(*data, name, assigned) : kind,
            std::move(call_arguments), puts ? &assigned : nullptr,
            saved_offset);
        in.execute_ = saved_execute;
        in.offset_ = saved_offset;
        if (!value.has_value()) {
            number = in.err_number_ != 0 ? in.err_number_ : 5;
            description = in.err_description_.empty()
                              ? std::string{"Application-defined error"}
                              : in.err_description_;
            in.clear_error_for_retry();
            return false;
        }
        result = std::move(*value);
        return true;
    }

    static std::optional<Value> create(Interpreter& in,
                                       const std::string& class_key) {
        const auto saved_offset = in.offset_;
        const bool saved_execute = in.execute_;
        in.execute_ = true;
        auto made = in.instantiate_class(class_key, saved_offset);
        in.execute_ = saved_execute;
        in.offset_ = saved_offset;
        if (!made.has_value()) {
            in.clear_error_for_retry();
        }
        return made;
    }
};

namespace {

long g_served_objects = 0;
long g_served_locks = 0;
bool g_served_any = false;

[[nodiscard]] HRESULT export_value(Interpreter& in, const Value& value,
                                   VARIANT& out);

class ServedObject final : public IDispatch,
                           public IConnectionPointContainer,
                           public IConnectionPoint,
                           public IProvideClassInfo2 {
public:
    ServedObject(Interpreter* interpreter, std::shared_ptr<InstanceData> data)
        : interpreter_(interpreter), data_(std::move(data)) {
        ++g_served_objects;
        g_served_any = true;
        data_->external_sink = [this](const std::string& event,
                                      const std::vector<CallArgument>& args) {
            fire(event, args);
        };
    }
    ~ServedObject() {
        data_->external_sink = nullptr;
        for (auto* sink : sinks_) {
            sink->Release();
        }
        --g_served_objects;
    }

    // IUnknown (shared by every interface of the object).
    STDMETHODIMP QueryInterface(REFIID requested, void** result) override {
        if (requested == IID_IUnknown || requested == IID_IDispatch ||
            (types() != nullptr && requested == types()->interface_iid)) {
            *result = static_cast<IDispatch*>(this);
        } else if (requested == IID_IConnectionPointContainer) {
            *result = static_cast<IConnectionPointContainer*>(this);
        } else if (requested == IID_IProvideClassInfo ||
                   requested == IID_IProvideClassInfo2) {
            *result = static_cast<IProvideClassInfo2*>(this);
        } else if (requested == IID_IConnectionPoint) {
            *result = static_cast<IConnectionPoint*>(this);
        } else {
            *result = nullptr;
            return E_NOINTERFACE;
        }
        AddRef();
        return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return ++references_; }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG remaining = --references_;
        if (remaining == 0) {
            delete this;
        }
        return remaining;
    }

    // IDispatch
    STDMETHODIMP GetTypeInfoCount(UINT* count) override {
        *count = types() != nullptr ? 1U : 0U;
        return S_OK;
    }
    STDMETHODIMP GetTypeInfo(UINT index, LCID, ITypeInfo** info) override {
        *info = nullptr;
        if (index != 0 || types() == nullptr) {
            return DISP_E_BADINDEX;
        }
        *info = types()->interface_info;
        (*info)->AddRef();
        return S_OK;
    }
    STDMETHODIMP GetIDsOfNames(REFIID, LPOLESTR* names, UINT count, LCID,
                               DISPID* ids) override {
        HRESULT result = S_OK;
        for (UINT i = 0; i < count; ++i) {
            ids[i] = DISPID_UNKNOWN;
            if (i > 0) {
                result = DISP_E_UNKNOWNNAME;  // named arguments
                continue;
            }
            std::string name = narrow(names[i], wcslen(names[i]));
            for (auto& c : name) {
                c = static_cast<char>(
                    std::tolower(static_cast<unsigned char>(c)));
            }
            if (types() != nullptr) {
                const auto found = types()->member_ids.find(name);
                if (found != types()->member_ids.end()) {
                    ids[i] = found->second;
                    continue;
                }
            }
            result = DISP_E_UNKNOWNNAME;
        }
        return result;
    }
    STDMETHODIMP Invoke(DISPID member, REFIID, LCID, WORD flags,
                        DISPPARAMS* params, VARIANT* result, EXCEPINFO* error,
                        UINT* bad_argument) override {
        static_cast<void>(bad_argument);
        std::string name;
        if (member != DISPID_VALUE) {
            bool known = false;
            if (types() != nullptr) {
                for (const auto& [text, id] : types()->member_ids) {
                    if (id == member) {
                        name = text;
                        known = true;
                        break;
                    }
                }
            }
            if (!known) {
                return DISP_E_MEMBERNOTFOUND;
            }
        }
        const bool put =
            (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) != 0;
        // Arguments arrive last-first.
        std::vector<Value> arguments;
        for (UINT i = params->cArgs; i > 0; --i) {
            arguments.push_back(variant_to_value(params->rgvarg[i - 1U]));
        }
        int kind = kCallRead;  // a property get or a method
        if (put) {
            kind = kCallLet;
        } else if ((flags & DISPATCH_PROPERTYGET) == 0) {
            kind = kCallMethod;
        }
        const auto keep = data_;
        Value value{Empty{}};
        long number = 0;
        std::string description;
        if (!ComServerSupport::call(*interpreter_, keep, name, kind, arguments,
                                    value, number, description)) {
            if (error != nullptr) {
                *error = EXCEPINFO{};
                error->scode = static_cast<SCODE>(
                    0x800A0000 | static_cast<unsigned>(number & 0xFFFF));
                error->bstrSource = SysAllocString(L"WFC");
                const auto wide = widen(description);
                error->bstrDescription = SysAllocStringLen(
                    wide.data(), static_cast<UINT>(wide.size()));
            }
            return DISP_E_EXCEPTION;
        }
        if (result != nullptr) {
            VariantInit(result);
            if (!put) {
                return export_value(*interpreter_, value, *result);
            }
        }
        return S_OK;
    }

    // IConnectionPointContainer
    STDMETHODIMP EnumConnectionPoints(IEnumConnectionPoints**) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP FindConnectionPoint(REFIID iid,
                                     IConnectionPoint** point) override {
        *point = nullptr;
        if (types() == nullptr || iid != types()->events_iid) {
            return CONNECT_E_NOCONNECTION;
        }
        *point = static_cast<IConnectionPoint*>(this);
        AddRef();
        return S_OK;
    }

    // IConnectionPoint (the one outgoing interface)
    STDMETHODIMP GetConnectionInterface(IID* iid) override {
        if (types() == nullptr) {
            return E_UNEXPECTED;
        }
        *iid = types()->events_iid;
        return S_OK;
    }
    STDMETHODIMP GetConnectionPointContainer(
        IConnectionPointContainer** container) override {
        *container = static_cast<IConnectionPointContainer*>(this);
        AddRef();
        return S_OK;
    }
    STDMETHODIMP Advise(IUnknown* sink, DWORD* cookie) override {
        IDispatch* dispatch = nullptr;
        if (sink == nullptr ||
            FAILED(sink->QueryInterface(IID_IDispatch,
                                        reinterpret_cast<void**>(&dispatch)))) {
            return CONNECT_E_CANNOTCONNECT;
        }
        sinks_.push_back(dispatch);
        *cookie = static_cast<DWORD>(sinks_.size());
        return S_OK;
    }
    STDMETHODIMP Unadvise(DWORD cookie) override {
        if (cookie == 0 || cookie > sinks_.size() ||
            sinks_[cookie - 1U] == nullptr) {
            return CONNECT_E_NOCONNECTION;
        }
        sinks_[cookie - 1U]->Release();
        sinks_[cookie - 1U] = nullptr;
        return S_OK;
    }
    STDMETHODIMP EnumConnections(IEnumConnections**) override {
        return E_NOTIMPL;
    }

    // IProvideClassInfo2
    STDMETHODIMP GetClassInfo(ITypeInfo** info) override {
        *info = nullptr;
        if (types() == nullptr) {
            return E_NOTIMPL;
        }
        *info = types()->class_info;
        (*info)->AddRef();
        return S_OK;
    }
    STDMETHODIMP GetGUID(DWORD kind, GUID* guid) override {
        if (types() == nullptr || kind != GUIDKIND_DEFAULT_SOURCE_DISP_IID) {
            return E_INVALIDARG;
        }
        *guid = types()->events_iid;
        return S_OK;
    }

private:
    [[nodiscard]] ServedTypes* types() {
        const auto found = served_types().find(data_->class_name);
        return found == served_types().end() ? nullptr : &found->second;
    }

    // A `RaiseEvent` of the served object: call every advised client sink.
    void fire(const std::string& event,
              const std::vector<CallArgument>& arguments) {
        if (types() == nullptr) {
            return;
        }
        const auto found = types()->event_ids.find(event);
        if (found == types()->event_ids.end()) {
            return;
        }
        std::vector<VARIANTARG> packed(arguments.size());
        for (std::size_t i = 0; i < arguments.size(); ++i) {
            // Arguments go last-first.
            VARIANTARG& slot = packed[arguments.size() - 1U - i];
            VariantInit(&slot);
            static_cast<void>(
                export_value(*interpreter_, arguments[i].value, slot));
        }
        DISPPARAMS params{};
        params.cArgs = static_cast<UINT>(packed.size());
        params.rgvarg = packed.empty() ? nullptr : packed.data();
        const auto snapshot = sinks_;
        for (IDispatch* sink : snapshot) {
            if (sink != nullptr) {
                sink->Invoke(found->second, IID_NULL, LOCALE_USER_DEFAULT,
                             DISPATCH_METHOD, &params, nullptr, nullptr,
                             nullptr);
            }
        }
        for (auto& item : packed) {
            VariantClear(&item);
        }
    }

    Interpreter* interpreter_;
    std::shared_ptr<InstanceData> data_;
    std::vector<IDispatch*> sinks_;
    ULONG references_{1};
};

[[nodiscard]] HRESULT export_value(Interpreter& in, const Value& value,
                                   VARIANT& out) {
    if (const auto* object = std::get_if<ObjectInstance>(&value);
        object != nullptr && object->data != nullptr &&
        object->data->com == nullptr && object->data->native == nullptr) {
        // A WFC object leaves through a new dispatch wrapper.
        out.vt = VT_DISPATCH;
        out.pdispVal = new ServedObject(&in, object->data);
        return S_OK;
    }
    return value_to_variant(value, out) ? S_OK : DISP_E_TYPEMISMATCH;
}

class ServedFactory final : public IClassFactory {
public:
    ServedFactory(Interpreter* interpreter, std::string class_key)
        : interpreter_(interpreter), class_key_(std::move(class_key)) {}
    STDMETHODIMP QueryInterface(REFIID requested, void** result) override {
        if (requested == IID_IUnknown || requested == IID_IClassFactory) {
            *result = static_cast<IClassFactory*>(this);
            AddRef();
            return S_OK;
        }
        *result = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return ++references_; }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG remaining = --references_;
        if (remaining == 0) {
            delete this;
        }
        return remaining;
    }
    STDMETHODIMP CreateInstance(IUnknown* outer, REFIID requested,
                                void** result) override {
        *result = nullptr;
        if (outer != nullptr) {
            return CLASS_E_NOAGGREGATION;
        }
        const auto made = ComServerSupport::create(*interpreter_, class_key_);
        const auto* held =
            made.has_value() ? std::get_if<ObjectInstance>(&*made) : nullptr;
        if (held == nullptr || held->data == nullptr) {
            return E_FAIL;
        }
        auto* const object = new ServedObject(interpreter_, held->data);
        const HRESULT status = object->QueryInterface(requested, result);
        object->Release();
        return status;
    }
    STDMETHODIMP LockServer(BOOL lock) override {
        g_served_locks += lock != FALSE ? 1 : -1;
        return S_OK;
    }

private:
    Interpreter* interpreter_;
    std::string class_key_;
    ULONG references_{1};
};

}  // namespace

// Builds the type library of the served classes: for each class a dispatch
// interface (`_Class`), an event interface (`__Class`) and the coclass. Every
// parameter and result is a Variant, matching the late-bound semantics of the
// classes themselves. The library is saved to `path` and loaded back.
bool ComServerSupport::build_typelib(
    Interpreter& in, const std::vector<wfc::ServedClass>& served,
    const std::string& project, const std::string& path) {
    ICreateTypeLib2* creator = nullptr;
    if (FAILED(CreateTypeLib2(sizeof(void*) == 8 ? SYS_WIN64 : SYS_WIN32,
                              widen(path).c_str(), &creator)) ||
        creator == nullptr) {
        return false;
    }
    const auto guid_of = [](const std::string& text) {
        GUID guid{};
        CLSIDFromString(widen(wfc::clsid_for_progid(text)).c_str(), &guid);
        return guid;
    };
    std::wstring library_name = widen(project.empty() ? "Project1" : project);
    creator->SetName(library_name.data());
    creator->SetGuid(
        guid_of((project.empty() ? "Project1" : project) + ".typelib"));
    creator->SetVersion(1, 0);
    creator->SetLcid(0);

    struct Pending {
        std::string key;
        std::string display;
        GUID events_iid{};
        GUID interface_iid{};
        GUID class_iid{};
    };
    std::vector<Pending> pending;
    for (const auto& entry : served) {
        std::string key;
        for (const char c : entry.class_name) {
            key.push_back(ascii_lower(c));
        }
        const auto found = in.class_definitions_.find(key);
        if (found == in.class_definitions_.end()) {
            continue;
        }
        const ClassDef& definition = found->second;
        Pending item;
        item.key = key;
        item.display = entry.class_name;
        item.class_iid = guid_of(entry.progid);
        item.interface_iid = guid_of(entry.progid + "._Interface");
        item.events_iid = guid_of(entry.progid + "._Events");
        ServedTypes types;
        types.interface_iid = item.interface_iid;
        types.events_iid = item.events_iid;

        ICreateTypeInfo* interface_info = nullptr;
        ICreateTypeInfo* events_info = nullptr;
        ICreateTypeInfo* class_info = nullptr;
        std::wstring interface_name = widen("_" + entry.class_name);
        std::wstring events_name = widen("__" + entry.class_name);
        std::wstring class_name = widen(entry.class_name);
        if (FAILED(creator->CreateTypeInfo(interface_name.data(),
                                           TKIND_DISPATCH, &interface_info)) ||
            FAILED(creator->CreateTypeInfo(events_name.data(), TKIND_DISPATCH,
                                           &events_info)) ||
            FAILED(creator->CreateTypeInfo(class_name.data(), TKIND_COCLASS,
                                           &class_info))) {
            creator->Release();
            return false;
        }
        interface_info->SetGuid(item.interface_iid);
        events_info->SetGuid(item.events_iid);
        class_info->SetGuid(item.class_iid);

        UINT function_index = 0;
        const auto add_function =
            [&](ICreateTypeInfo* info, const std::string& name, const DISPID id,
                const INVOKEKIND kind,
                const std::vector<ProcedureParameter>& parameters,
                const bool returns, const bool extra_value) {
                std::vector<ELEMDESC> elements(parameters.size() +
                                               (extra_value ? 1U : 0U));
                SHORT optional_count = 0;
                for (std::size_t i = 0; i < elements.size(); ++i) {
                    elements[i] = ELEMDESC{};
                    elements[i].tdesc.vt = VT_VARIANT;
                    const bool optional =
                        i < parameters.size() && parameters[i].is_optional;
                    elements[i].paramdesc.wParamFlags =
                        optional ? PARAMFLAG_FOPT : PARAMFLAG_FIN;
                    if (optional) {
                        ++optional_count;
                    }
                }
                FUNCDESC description{};
                description.memid = id;
                description.funckind = FUNC_DISPATCH;
                description.invkind = kind;
                description.callconv = CC_STDCALL;
                description.cParams = static_cast<SHORT>(elements.size());
                description.cParamsOpt = optional_count;
                description.lprgelemdescParam =
                    elements.empty() ? nullptr : elements.data();
                description.elemdescFunc.tdesc.vt =
                    static_cast<VARTYPE>(returns ? VT_VARIANT : VT_VOID);
                if (FAILED(info->AddFuncDesc(function_index, &description))) {
                    return;
                }
                std::vector<std::wstring> wide_names{widen(name)};
                for (std::size_t i = 0; i < elements.size(); ++i) {
                    wide_names.push_back(i < parameters.size() &&
                                                 !parameters[i].name.empty()
                                             ? widen(parameters[i].name)
                                             : L"Value");
                }
                std::vector<LPOLESTR> pointers;
                for (auto& text : wide_names) {
                    pointers.push_back(text.data());
                }
                info->SetFuncAndParamNames(function_index, pointers.data(),
                                           static_cast<UINT>(pointers.size()));
                ++function_index;
            };

        // Members: one DISPID per name, shared by its Get/Let/Set accessors.
        DISPID next_id = 1;
        const auto id_of = [&](const std::string& name) {
            const auto known = types.member_ids.find(name);
            if (known != types.member_ids.end()) {
                return known->second;
            }
            const DISPID id = name == definition.default_member &&
                                      !definition.default_member.empty()
                                  ? DISPID_VALUE
                                  : next_id++;
            types.member_ids.emplace(name, id);
            return id;
        };
        for (const auto& [name, procedure] : definition.methods) {
            if (!procedure.is_private && name.rfind("class_", 0) != 0) {
                add_function(interface_info, name, id_of(name), INVOKE_FUNC,
                             procedure.parameters, procedure.is_function,
                             false);
            }
        }
        for (const auto& [name, procedure] : definition.property_get) {
            if (!procedure.is_private) {
                add_function(interface_info, name, id_of(name),
                             INVOKE_PROPERTYGET, procedure.parameters, true,
                             false);
            }
        }
        for (const auto& [name, procedure] : definition.property_let) {
            if (!procedure.is_private) {
                // The value is already the last declared parameter.
                add_function(interface_info, name, id_of(name),
                             INVOKE_PROPERTYPUT, procedure.parameters, false,
                             false);
            }
        }
        for (const auto& [name, procedure] : definition.property_set) {
            if (!procedure.is_private) {
                add_function(interface_info, name, id_of(name),
                             INVOKE_PROPERTYPUTREF, procedure.parameters, false,
                             false);
            }
        }
        for (const auto& [name, field] : definition.fields) {
            if (!field.is_private) {
                add_function(interface_info, name, id_of(name),
                             INVOKE_PROPERTYGET, {}, true, false);
                add_function(interface_info, name, id_of(name),
                             INVOKE_PROPERTYPUT, {}, false, true);
            }
        }
        interface_info->LayOut();

        function_index = 0;
        DISPID event_id = 1;
        for (const auto& [name, procedure] : definition.events) {
            types.event_ids.emplace(name, event_id);
            add_function(events_info, name, event_id++, INVOKE_FUNC,
                         procedure.parameters, false, false);
        }
        events_info->LayOut();

        HREFTYPE interface_reference = 0;
        HREFTYPE events_reference = 0;
        ITypeInfo* interface_base = nullptr;
        ITypeInfo* events_base = nullptr;
        interface_info->QueryInterface(
            IID_ITypeInfo, reinterpret_cast<void**>(&interface_base));
        events_info->QueryInterface(IID_ITypeInfo,
                                    reinterpret_cast<void**>(&events_base));
        class_info->AddRefTypeInfo(interface_base, &interface_reference);
        class_info->AddRefTypeInfo(events_base, &events_reference);
        interface_base->Release();
        events_base->Release();
        class_info->AddImplType(0, interface_reference);
        class_info->SetImplTypeFlags(0, IMPLTYPEFLAG_FDEFAULT);
        class_info->AddImplType(1, events_reference);
        class_info->SetImplTypeFlags(
            1, IMPLTYPEFLAG_FDEFAULT | IMPLTYPEFLAG_FSOURCE);
        class_info->SetTypeFlags(TYPEFLAG_FCANCREATE);
        class_info->LayOut();
        interface_info->Release();
        events_info->Release();
        class_info->Release();
        served_types()[key] = std::move(types);
        pending.push_back(std::move(item));
    }
    const HRESULT saved = creator->SaveAllChanges();
    creator->Release();
    if (FAILED(saved)) {
        return false;
    }
    ITypeLib* library = nullptr;
    if (FAILED(LoadTypeLibEx(widen(path).c_str(), REGKIND_NONE, &library)) ||
        library == nullptr) {
        return false;
    }
    for (const auto& item : pending) {
        auto& types = served_types()[item.key];
        library->GetTypeInfoOfGuid(item.class_iid, &types.class_info);
        library->GetTypeInfoOfGuid(item.interface_iid, &types.interface_info);
        library->GetTypeInfoOfGuid(item.events_iid, &types.events_info);
    }
    library->Release();
    return true;
}

bool Interpreter::com_serve() {
    ensure_apartment();
    served_ = wfc::served_classes(project_name_, class_sources_);
    {
        std::string path = typelib_path_;
        if (path.empty()) {
            wchar_t folder[MAX_PATH];
            GetTempPathW(MAX_PATH, folder);
            path = narrow(folder, wcslen(folder)) + "wfc_" +
                   (project_name_.empty() ? "Project1" : project_name_) +
                   ".tlb";
        }
        static_cast<void>(ComServerSupport::build_typelib(*this, served_,
                                                          project_name_, path));
    }
    const DWORD context =
        CLSCTX_INPROC_SERVER |
        (serve_mode_ == "server" ? static_cast<DWORD>(CLSCTX_LOCAL_SERVER)
                                 : 0U);
    for (const auto& entry : served_) {
        std::string key;
        for (const char c : entry.class_name) {
            key.push_back(ascii_lower(c));
        }
        CLSID class_id{};
        if (!class_definitions_.contains(key) ||
            FAILED(CLSIDFromString(widen(entry.clsid).c_str(), &class_id))) {
            continue;
        }
        auto* const factory = new ServedFactory(this, key);
        DWORD cookie = 0;
        if (SUCCEEDED(CoRegisterClassObject(class_id, factory, context,
                                            REGCLS_MULTIPLEUSE, &cookie))) {
            served_cookies_.push_back(cookie);
        }
        factory->Release();
    }
    return true;
}

void Interpreter::com_serve_loop() {
    if (serve_mode_ != "server") {
        return;
    }
    const DWORD started = GetTickCount();
    MSG message;
    while (true) {
        if (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
                break;
            }
            TranslateMessage(&message);
            DispatchMessageW(&message);
            continue;
        }
        if (g_served_any && g_served_objects == 0 && g_served_locks == 0) {
            break;  // the last object was released
        }
        if (serve_timeout_ms_ > 0 &&
            GetTickCount() - started > static_cast<DWORD>(serve_timeout_ms_)) {
            break;
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 50, QS_ALLINPUT);
    }
}

void Interpreter::com_unserve() {
    for (const DWORD cookie : served_cookies_) {
        CoRevokeClassObject(cookie);
    }
    served_cookies_.clear();
}

std::string Interpreter::served_clsid(const std::string& progid) const {
    std::string wanted;
    for (const char c : progid) {
        wanted.push_back(ascii_lower(c));
    }
    for (const auto& entry : served_) {
        std::string candidate;
        for (const char c : entry.progid) {
            candidate.push_back(ascii_lower(c));
        }
        if (candidate == wanted) {
            return entry.clsid;
        }
    }
    return {};
}

#endif  // _WIN32

}  // namespace wfc::detail
