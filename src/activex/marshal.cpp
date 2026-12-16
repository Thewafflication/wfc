#if defined(_WIN32) && !defined(__WINE__)

#define NOMINMAX
#include <windows.h>
// The order matters: windows.h comes first.
#include "marshal.hpp"

#include <algorithm>
#include <cstring>

#include "../interpreter/com_values.hpp"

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

}  // namespace

Value read_value(const ComType& type, const void* const at, bool& omitted) {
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
    ComType type;
    type.type = static_cast<VARTYPE>(reference.vt & VT_TYPEMASK);
    type.is_array = (reference.vt & VT_ARRAY) != 0;
    return write_value(type, value, reference.byref, true);
}

}  // namespace wfc::activex

#endif
