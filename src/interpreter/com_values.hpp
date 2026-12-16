// The conversions between the Values of the runtime and the VARIANTs of COM
// (com_automation.cpp), for the COM server of an ActiveX DLL (ADR-0015).
// Windows only: include it after <windows.h> and <oleauto.h>.
#pragma once

#include "vb_value.hpp"

namespace wfc::detail {

// The value a VARIANT holds or refers to; the VARIANT keeps its own.
[[nodiscard]] Value value_of_variant(const VARIANT& variant);

// Writes the value into `out`, which the caller clears; false when the value
// is an object that other programs cannot use.
[[nodiscard]] bool variant_of_value(const Value& value, VARIANT& out);

}  // namespace wfc::detail
