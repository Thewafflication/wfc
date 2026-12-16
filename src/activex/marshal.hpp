// Values of the program from and to the memory of a COM caller (ADR-0015).
// Windows only; include it after <windows.h>.
#pragma once

#include "../interpreter/vb_value.hpp"
#include "interfaces.hpp"

namespace wfc::activex {

// The value of the given type at `at`, which the caller keeps. `omitted` is
// set for a Variant that stands for an argument left out.
[[nodiscard]] wfc::detail::Value read_value(const ComType& type, const void* at,
                                            bool& omitted);

// Writes the value to `at` in the given type. With `replace` what is there is
// given back first; otherwise the memory is fresh.
[[nodiscard]] HRESULT write_value(const ComType& type,
                                  const wfc::detail::Value& value, void* at,
                                  bool replace);

// The records of `array`, or an array that is not dimensioned for none.
[[nodiscard]] wfc::detail::Value read_records(const ComRecord& record,
                                              SAFEARRAY* array);

// The value (a record, or an array of them) in an empty VARIANT.
[[nodiscard]] HRESULT write_record(const ComRecord& record,
                                   const wfc::detail::Value& value,
                                   VARIANT& into);

// The same for the variable a VARIANT refers to (VT_BYREF).
[[nodiscard]] HRESULT write_through(const VARIANT& reference,
                                    const wfc::detail::Value& value);

}  // namespace wfc::activex
