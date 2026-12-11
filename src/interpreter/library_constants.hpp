// The enumerations of the type libraries that come with VB6 and of its common
// controls: VBA, VBRUN, stdole, MSComctlLib, MSComCtl2, MSComDlg and
// MSWinsockLib. Internal to WFC; names are lower case.

#ifndef WFC_INTERPRETER_LIBRARY_CONSTANTS_HPP
#define WFC_INTERPRETER_LIBRARY_CONSTANTS_HPP

#include <cstdint>
#include <optional>
#include <string_view>

namespace wfc::detail {

// The value of a constant of any of these libraries (`vbSrcCopy`). Every
// name of the program itself comes before it.
[[nodiscard]] std::optional<std::int32_t> library_constant(
    std::string_view name);
// Whether `name` is one of the enumerations, which are Long as types.
[[nodiscard]] bool is_library_enumeration(std::string_view name);
// `DragConstants.vbCancel`: the constant as its enumeration has it.
[[nodiscard]] std::optional<std::int32_t> enumeration_constant(
    std::string_view enumeration, std::string_view name);
// Whether `name` is one of the libraries, as a qualifier (`VBRUN.vbCenter`).
[[nodiscard]] bool is_constants_library(std::string_view name) noexcept;

}  // namespace wfc::detail

#endif
