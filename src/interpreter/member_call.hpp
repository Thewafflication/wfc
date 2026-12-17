// Calls of members found by name at run time: the rules of Visual Basic 6 for
// the call type, the number of arguments and the error numbers
// (evidence/reference/call-by-name-probe). Internal to the WFC evaluator; not
// part of the public API.

#ifndef WFC_INTERPRETER_MEMBER_CALL_HPP
#define WFC_INTERPRETER_MEMBER_CALL_HPP

#include <string>
#include <vector>

#include "interpreter.hpp"

namespace wfc::detail {

// The call types of CallByName, which are those of IDispatch::Invoke. A plain
// `object.Name(...)` asks for a method or a property get.
inline constexpr int kCallMethod = 1;
inline constexpr int kCallGet = 2;
inline constexpr int kCallLet = 4;
inline constexpr int kCallSet = 8;
inline constexpr int kCallRead = kCallMethod | kCallGet;

// What an object has under one name. The parameters of an accessor that is not
// there are null; those of a Let or Set end with the assigned value.
struct MemberShape {
    const std::vector<ProcedureParameter>* method{};
    const std::vector<ProcedureParameter>* get{};
    const std::vector<ProcedureParameter>* let{};
    const std::vector<ProcedureParameter>* set{};
    enum class Field { none, typed, object, variant };
    Field field{Field::none};  // a Public variable
    // An object of a library (a Dictionary): a server of its own rather than a
    // class of Visual Basic. A Collection has methods only.
    bool library{};
    bool methods_only{};

    [[nodiscard]] bool known() const {
        return method != nullptr || get != nullptr || let != nullptr ||
               set != nullptr || field != Field::none;
    }
};

enum class MemberAccess { method, get, let, set, field };

struct MemberPlan {
    MemberAccess access{MemberAccess::method};
    // The arguments go to the default member of the object that the property,
    // function or variable gives.
    bool through{};
};

// How a call reaches the member, or the number of the error it raises. Named
// arguments are put in the order of the parameters; `arguments` does not have
// the assigned value. A `library` member that takes a Variant gets the
// "missing argument" value for one that is left out.
[[nodiscard]] Integer plan_member_call(const MemberShape& shape, int flags,
                                       std::vector<CallArgument>& arguments,
                                       MemberPlan& plan);

// The number that Err.Raise makes of the one it is given: an HRESULT that
// stands for an error of Visual Basic is that error, a number above 65535 is
// error 5.
[[nodiscard]] Integer raised_error_number(Integer number);

// The number Visual Basic gives an error that leaves a member called by name:
// as above, and 440 (Automation error) for any other HRESULT.
[[nodiscard]] Integer automation_error_number(Integer number);

}  // namespace wfc::detail

#endif  // WFC_INTERPRETER_MEMBER_CALL_HPP
