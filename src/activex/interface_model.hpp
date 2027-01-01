// The public interface of an ActiveX DLL project (ADR-0015): what its public
// classes declare, read from their source, in the order Visual Basic 6 gives
// the members of their COM interfaces. The type library writer makes the
// type library from it. Platform-neutral; internal to the build.
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace wfc::activex {

enum class Kind {
    none,
    byte,
    integer,
    long_integer,
    single_precision,
    double_precision,
    currency,
    date,
    string,
    boolean,
    variant,
    object,   // `As Object`, and a class of another library
    unknown,  // `As IUnknown`
    project_class,
    project_enum,
    project_record,
};

struct TypeRef final {
    Kind kind{Kind::variant};
    std::string name;  // of a class, an enum or a record, as declared
    bool is_array{};
};

using Constant = std::variant<double, std::string>;

struct ParameterInfo final {
    std::string name;
    TypeRef type;
    bool by_value{};
    bool by_address{};  // a Variant variable's value: a pointer, not ByRef
    bool is_optional{};
    bool is_param_array{};
    std::optional<Constant> default_value;
};

enum class MemberKind { method, get, let, set };

struct MemberInfo final {
    std::string name;
    MemberKind kind{MemberKind::method};
    bool is_variable{};  // a public variable's property
    // The parameters as the caller gives them; a Let or Set has the value
    // last.
    std::vector<ParameterInfo> parameters;
    std::optional<TypeRef> result;
    std::string description;
    std::optional<long> user_id;  // Attribute x.VB_UserMemId
    bool hidden{};
    std::size_t line{};
};

struct ClassInfo final {
    std::string name;
    std::string description;
    bool creatable{};
    bool global{};
    bool is_control{};  // a UserControl
    std::vector<MemberInfo> members;
    std::vector<MemberInfo> events;
    std::vector<std::string> implements;  // as written
};

struct EnumInfo final {
    std::string name;
    std::vector<std::pair<std::string, std::int32_t>> members;
};

// A field of a record. A dynamic array is `type.is_array`; one with bounds
// lies in the record itself.
struct FieldInfo final {
    std::string name;
    TypeRef type;
    std::optional<std::pair<std::int32_t, std::int32_t>> bounds;
};

// A public user-defined type of a public class.
struct RecordInfo final {
    std::string name;
    std::vector<FieldInfo> fields;
};

struct LibraryInfo final {
    std::string name;
    std::string description;
    std::vector<ClassInfo> classes;   // the public ones
    std::vector<EnumInfo> enums;      // of the public classes
    std::vector<RecordInfo> records;  // a record after those inside it
};

struct ClassText final {
    std::string name;
    std::string source;  // as the compiler reads it
    std::string raw;     // the file, with every attribute
    std::string file;
    bool is_form{};     // a form, or ...
    bool is_control{};  // ... a UserControl, which can be public
};

// Where the declarations cannot become a COM interface.
struct ModelError final {
    std::string text;  // empty: none
    std::string file;
    std::size_t line{};
};

// Reads the public classes. `constants` holds the whole-number constants and
// enum members of the program (lower case, and `enum.member`), and the names
// `enum x` and `type x` of what the standard modules declare.
[[nodiscard]] LibraryInfo read_library(
    const std::string& name, const std::string& description,
    const std::vector<ClassText>& classes,
    const std::map<std::string, std::int64_t>& constants, ModelError& error);

}  // namespace wfc::activex
