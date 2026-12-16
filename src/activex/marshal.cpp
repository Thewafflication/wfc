#if defined(_WIN32) && !defined(__WINE__)

#define NOMINMAX
#include <windows.h>
// The order matters: windows.h comes first.
#include "marshal.hpp"

#include <algorithm>
#include <cstring>

#include "../interpreter/com_values.hpp"
#include "../interpreter/interpreter.hpp"
#include "../interpreter/program_context.hpp"

namespace wfc::activex {

namespace {

using wfc::detail::Value;

// A VARIANT that gives back what it holds.
struct OwnedVariant final {
    OwnedVariant() { VariantInit(&held); }
    ~OwnedVariant() { VariantClear(&held); }
    OwnedVariant(const OwnedVariant&) = delete;
    OwnedVariant& operator=(const OwnedVariant&) = delete;
    VARIANT held;
};

// What the VARIANT holds, as bytes of the given type at `at`: the object is
// asked for its interface. The VARIANT no longer owns what it gave away.
[[nodiscard]] HRESULT move_out(const ComType& type, VARIANT& from,
                               void* const at) {
    if (type.type == VT_VARIANT) {
        std::memcpy(at, &from, sizeof(from));
        from.vt = VT_EMPTY;
        return S_OK;
    }
    if (type.type == VT_DISPATCH || type.type == VT_UNKNOWN) {
        IUnknown* made = nullptr;
        if (from.vt == VT_DISPATCH || from.vt == VT_UNKNOWN) {
            if (from.punkVal != nullptr) {
                const IID wanted = type.type == VT_UNKNOWN ? IID_IUnknown
                                   : type.iid == IID_NULL  ? IID_IDispatch
                                                           : type.iid;
                if (FAILED(from.punkVal->QueryInterface(
                        wanted, reinterpret_cast<void**>(&made)))) {
                    return DISP_E_TYPEMISMATCH;
                }
            }
        } else if (from.vt != VT_EMPTY) {
            return DISP_E_TYPEMISMATCH;
        }
        std::memcpy(at, &made, sizeof(made));
        return S_OK;
    }
    if (const HRESULT changed = VariantChangeType(&from, &from, 0, type.type);
        FAILED(changed)) {
        return changed;
    }
    std::memcpy(at, &from.llVal, type.size());
    from.vt = VT_EMPTY;
    return S_OK;
}

// The array of Variants `from` as an array of the given elements.
[[nodiscard]] HRESULT typed_array(const ComType& type, SAFEARRAY* const from,
                                  SAFEARRAY*& made) {
    const UINT dimensions = SafeArrayGetDim(from);
    std::vector<SAFEARRAYBOUND> bounds(from->rgsabound,
                                       from->rgsabound + dimensions);
    // The bounds lie right-most first; SafeArrayCreate wants them in order.
    std::reverse(bounds.begin(), bounds.end());
    made = SafeArrayCreate(type.type, dimensions, bounds.data());
    if (made == nullptr) {
        return E_OUTOFMEMORY;
    }
    std::size_t count = 1U;
    for (const auto& bound : bounds) {
        count *= bound.cElements;
    }
    ComType element = type;
    element.is_array = false;
    VARIANT* source = nullptr;
    std::uint8_t* target = nullptr;
    HRESULT result =
        SafeArrayAccessData(from, reinterpret_cast<void**>(&source));
    if (SUCCEEDED(result)) {
        result = SafeArrayAccessData(made, reinterpret_cast<void**>(&target));
        for (std::size_t i = 0; SUCCEEDED(result) && i < count; ++i) {
            result = move_out(element, source[i],
                              target + i * SafeArrayGetElemsize(made));
        }
        SafeArrayUnaccessData(made);
        SafeArrayUnaccessData(from);
    }
    if (FAILED(result)) {
        SafeArrayDestroy(made);
        made = nullptr;
    }
    return result;
}

// Puts an array where the caller has one.
[[nodiscard]] HRESULT put_array(SAFEARRAY* const made, void* const at,
                                const bool replace) {
    SAFEARRAY* old = nullptr;
    if (replace) {
        std::memcpy(&old, at, sizeof(old));
    }
    if (old != nullptr && made != nullptr &&
        SUCCEEDED(SafeArrayCopyData(made, old))) {
        // The same shape: the caller's array keeps its memory.
        SafeArrayDestroy(made);
        return S_OK;
    }
    if (old != nullptr && FAILED(SafeArrayDestroy(old))) {
        SafeArrayDestroy(made);
        return DISP_E_ARRAYISLOCKED;
    }
    std::memcpy(at, &made, sizeof(made));
    return S_OK;
}

// The bytes between the elements of an array in a record.
[[nodiscard]] std::size_t stride(const ComField& field) {
    return field.type.size();
}

// The record at `at` as the program has it.
[[nodiscard]] Value read_record(const ComRecord& record,
                                const std::uint8_t* const at) {
    auto* const bridge = wfc::detail::current_program().bridge;
    auto made = bridge != nullptr ? bridge->new_record(record.name)
                                  : std::optional<Value>{};
    auto* const held =
        made ? std::get_if<wfc::detail::ObjectInstance>(&*made) : nullptr;
    if (held == nullptr) {
        return Value{wfc::detail::Empty{}};
    }
    auto& variables = held->data->fields.variables;
    bool omitted = false;
    for (const auto& field : record.fields) {
        const auto found = variables.find(field.name);
        if (found == variables.end()) {
            continue;
        }
        const std::uint8_t* const where = at + field.offset;
        if (field.count == 0U) {
            Value value = read_value(field.type, where, omitted);
            auto* const array = std::get_if<wfc::detail::ArrayValue>(&value);
            if (field.type.is_array && array == nullptr) {
                continue;  // not dimensioned
            }
            if (array != nullptr) {
                array->is_dynamic = true;
            }
            found->second = std::move(value);
            continue;
        }
        auto* const array =
            std::get_if<wfc::detail::ArrayValue>(&found->second);
        for (std::size_t i = 0;
             array != nullptr && i < field.count && i < array->elements.size();
             ++i) {
            array->elements[i] =
                read_value(field.type, where + i * stride(field), omitted);
        }
    }
    return std::move(*made);
}

// Whether the value is a record of the type.
[[nodiscard]] const wfc::detail::ObjectInstance* record_in(
    const ComRecord& record, const Value& value) {
    const auto* const held = std::get_if<wfc::detail::ObjectInstance>(&value);
    return held != nullptr && held->data != nullptr &&
                   held->data->class_name == record.name
               ? held
               : nullptr;
}

// Writes the fields of a record; what is there is given back first.
[[nodiscard]] HRESULT write_fields(const ComRecord& record, const Value& value,
                                   std::uint8_t* const at) {
    const auto* const held = record_in(record, value);
    if (held == nullptr) {
        return DISP_E_TYPEMISMATCH;
    }
    const auto& variables = held->data->fields.variables;
    for (const auto& field : record.fields) {
        const auto found = variables.find(field.name);
        if (found == variables.end()) {
            continue;
        }
        std::uint8_t* const where = at + field.offset;
        if (field.count == 0U) {
            if (const HRESULT result =
                    write_value(field.type, found->second, where, true);
                FAILED(result)) {
                return result;
            }
            continue;
        }
        const auto* const array =
            std::get_if<wfc::detail::ArrayValue>(&found->second);
        for (std::size_t i = 0;
             array != nullptr && i < field.count && i < array->elements.size();
             ++i) {
            if (const HRESULT result =
                    write_value(field.type, array->elements[i],
                                where + i * stride(field), true);
                FAILED(result)) {
                return result;
            }
        }
    }
    return S_OK;
}

// The array of records as COM has it; null when it is not dimensioned.
[[nodiscard]] HRESULT array_of_records(const ComRecord& record,
                                       const Value& value, SAFEARRAY*& made) {
    made = nullptr;
    if (std::holds_alternative<wfc::detail::Empty>(value)) {
        return S_OK;
    }
    const auto* const array = std::get_if<wfc::detail::ArrayValue>(&value);
    if (array == nullptr) {
        return DISP_E_TYPEMISMATCH;
    }
    if (!array->is_allocated) {
        return S_OK;
    }
    std::vector<SAFEARRAYBOUND> bounds;
    for (const auto& [low, high] : array->dimensions) {
        bounds.push_back({static_cast<ULONG>(high - low + 1), low});
    }
    if (bounds.empty()) {
        bounds.push_back(
            {static_cast<ULONG>(array->elements.size()), array->lower_bound});
    }
    made = SafeArrayCreateEx(VT_RECORD, static_cast<UINT>(bounds.size()),
                             bounds.data(), record.info.get());
    if (made == nullptr) {
        return E_OUTOFMEMORY;
    }
    HRESULT result = S_OK;
    std::vector<LONG> index(bounds.size());
    for (std::size_t i = 0; SUCCEEDED(result) && i < array->elements.size();
         ++i) {
        // The program has the last index run fastest.
        std::size_t rest = i;
        for (std::size_t d = bounds.size(); d-- > 0U;) {
            index[d] = bounds[d].lLbound +
                       static_cast<LONG>(rest % bounds[d].cElements);
            rest /= bounds[d].cElements;
        }
        void* where = nullptr;
        result = SafeArrayPtrOfIndex(made, index.data(), &where);
        if (SUCCEEDED(result)) {
            result = write_fields(record, array->elements[i],
                                  static_cast<std::uint8_t*>(where));
        }
    }
    if (FAILED(result)) {
        SafeArrayDestroy(made);
        made = nullptr;
    }
    return result;
}

[[nodiscard]] HRESULT write_array(const ComType& type, VARIANT& from,
                                  void* const at, const bool replace) {
    SAFEARRAY* made = nullptr;
    if ((from.vt & VT_ARRAY) != 0) {
        if ((from.vt & VT_TYPEMASK) == type.type) {
            made = from.parray;
            from.vt = VT_EMPTY;
        } else if ((from.vt & VT_TYPEMASK) == VT_VARIANT) {
            if (const HRESULT result = typed_array(type, from.parray, made);
                FAILED(result)) {
                return result;
            }
        } else {
            return DISP_E_TYPEMISMATCH;
        }
    } else if (from.vt != VT_EMPTY) {
        return DISP_E_TYPEMISMATCH;
    }
    return put_array(made, at, replace);
}

}  // namespace
Value read_records(const ComRecord& record, SAFEARRAY* const array) {
    wfc::detail::ArrayValue result{};
    result.is_dynamic = true;
    result.is_object_element = true;
    result.element_class_name = record.name;
    if (array == nullptr) {
        result.is_allocated = false;
        return Value{std::move(result)};
    }
    const UINT dimensions = SafeArrayGetDim(array);
    std::vector<std::pair<LONG, LONG>> bounds(dimensions);
    std::size_t total = 1U;
    for (UINT d = 0; d < dimensions; ++d) {
        auto& [low, high] = bounds[d];
        SafeArrayGetLBound(array, d + 1U, &low);
        SafeArrayGetUBound(array, d + 1U, &high);
        total *= high >= low ? static_cast<std::size_t>(high - low + 1) : 0U;
    }
    std::vector<LONG> index(dimensions);
    for (std::size_t i = 0; i < total; ++i) {
        std::size_t rest = i;
        for (std::size_t d = dimensions; d-- > 0U;) {
            const auto size = static_cast<std::size_t>(bounds[d].second -
                                                       bounds[d].first + 1);
            index[d] = bounds[d].first + static_cast<LONG>(rest % size);
            rest /= size;
        }
        void* where = nullptr;
        if (SUCCEEDED(SafeArrayPtrOfIndex(array, index.data(), &where))) {
            result.elements.push_back(
                read_record(record, static_cast<const std::uint8_t*>(where)));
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

HRESULT write_record(const ComRecord& record, const Value& value,
                     VARIANT& into) {
    if (std::holds_alternative<wfc::detail::ArrayValue>(value)) {
        const HRESULT result = array_of_records(record, value, into.parray);
        if (SUCCEEDED(result)) {
            into.vt = VT_ARRAY | VT_RECORD;
        }
        return result;
    }
    void* const made = record.info->RecordCreate();
    if (made == nullptr) {
        return E_OUTOFMEMORY;
    }
    const HRESULT result =
        write_fields(record, value, static_cast<std::uint8_t*>(made));
    if (FAILED(result)) {
        record.info->RecordDestroy(made);
        return result;
    }
    into.vt = VT_RECORD;
    into.pvRecord = made;
    into.pRecInfo = record.info.get();
    into.pRecInfo->AddRef();
    return S_OK;
}

Value read_value(const ComType& type, const void* const at, bool& omitted) {
    if (type.type == VT_RECORD) {
        if (type.record == nullptr) {
            return Value{wfc::detail::Empty{}};
        }
        if (!type.is_array) {
            return read_record(*type.record,
                               static_cast<const std::uint8_t*>(at));
        }
        return read_records(*type.record, *static_cast<SAFEARRAY* const*>(at));
    }
    VARIANT seen;
    VariantInit(&seen);
    if (type.is_array) {
        seen.vt = static_cast<VARTYPE>(VT_ARRAY | type.type);
        std::memcpy(&seen.parray, at, sizeof(seen.parray));
    } else if (type.type == VT_VARIANT) {
        std::memcpy(&seen, at, sizeof(seen));
        if (seen.vt == (VT_BYREF | VT_VARIANT) && seen.pvarVal != nullptr) {
            seen = *seen.pvarVal;
        }
        if (seen.vt == VT_ERROR && seen.scode == DISP_E_PARAMNOTFOUND) {
            omitted = true;
            return Value{wfc::detail::Empty{}};
        }
    } else {
        seen.vt = type.type;
        std::memcpy(&seen.llVal, at, type.size());
    }
    return wfc::detail::value_of_variant(seen);
}

HRESULT write_value(const ComType& type, const Value& value, void* const at,
                    const bool replace) {
    if (type.type == VT_RECORD) {
        if (type.record == nullptr) {
            return DISP_E_TYPEMISMATCH;
        }
        if (!type.is_array) {
            return write_fields(*type.record, value,
                                static_cast<std::uint8_t*>(at));
        }
        SAFEARRAY* array = nullptr;
        const HRESULT result = array_of_records(*type.record, value, array);
        return FAILED(result) ? result : put_array(array, at, replace);
    }
    OwnedVariant made;
    if (!wfc::detail::variant_of_value(value, made.held)) {
        return DISP_E_TYPEMISMATCH;
    }
    if (type.is_array) {
        return write_array(type, made.held, at, replace);
    }
    if (!replace) {
        return move_out(type, made.held, at);
    }
    if (type.type == VT_VARIANT) {
        auto* const target = static_cast<VARIANT*>(at);
        if ((target->vt & VT_BYREF) != 0) {
            return write_through(*target, value);
        }
    }
    alignas(VARIANT) std::uint8_t bytes[sizeof(VARIANT)] = {};
    if (const HRESULT result = move_out(type, made.held, bytes);
        FAILED(result)) {
        return result;
    }
    if (type.type == VT_VARIANT) {
        VariantClear(static_cast<VARIANT*>(at));
    } else if (type.type == VT_BSTR) {
        SysFreeString(*static_cast<BSTR*>(at));
    }
    IUnknown* old = nullptr;
    if (type.type == VT_DISPATCH || type.type == VT_UNKNOWN) {
        old = *static_cast<IUnknown**>(at);
    }
    std::memcpy(at, bytes, type.size());
    if (old != nullptr) {
        old->Release();  // last: it may run code of the caller
    }
    return S_OK;
}

HRESULT write_through(const VARIANT& reference, const Value& value) {
    if (reference.byref == nullptr) {
        return S_OK;
    }
    if ((reference.vt & VT_TYPEMASK) == VT_RECORD) {
        // The program's records cross in a VARIANT.
        OwnedVariant made;
        if (!wfc::detail::variant_of_value(value, made.held) ||
            made.held.vt != (reference.vt & ~VT_BYREF)) {
            return DISP_E_TYPEMISMATCH;
        }
        if ((reference.vt & VT_ARRAY) != 0) {
            SAFEARRAY* const array = made.held.parray;
            made.held.vt = VT_EMPTY;
            return put_array(array, reference.byref, true);
        }
        return reference.pRecInfo == nullptr ||
                       reference.pRecInfo->IsMatchingType(made.held.pRecInfo) ==
                           FALSE
                   ? DISP_E_TYPEMISMATCH
                   : reference.pRecInfo->RecordCopy(made.held.pvRecord,
                                                    reference.pvRecord);
    }
    ComType type;
    type.type = static_cast<VARTYPE>(reference.vt & VT_TYPEMASK);
    type.is_array = (reference.vt & VT_ARRAY) != 0;
    return write_value(type, value, reference.byref, true);
}

}  // namespace wfc::activex

#endif
