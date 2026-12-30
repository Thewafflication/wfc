#pragma once

// The abstract syntax tree of the native compiler front end (ADR-0008). It
// covers the language subset the compiler supports so far; the parser reports
// every construct outside it with a diagnostic that names it.

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace wfc::compiler {

// The VB types the compiler knows.
enum class VbType {
    none,  // a Sub has no value
    boolean,
    byte,  // 0 to 255, held in 32 bits
    integer,
    long_integer,
    single_precision,
    double_precision,
    string,
    variant,  // a handle to a boxed interpreter value (ADR-0009)
    object,   // a class instance (its class name is kept beside the type) or
              // a late-bound object (empty class name)
    record,   // a user-defined type: its name is kept beside the type
};

struct Position final {
    std::size_t line{};
    std::size_t column{};
};

struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

enum class ExprKind {
    integer_literal,
    real_literal,
    string_literal,
    date_literal,  // `#1/5/2020#`: text = the serial of the date, as digits
    boolean_literal,
    name,         // a variable, or a function called without arguments
    call,         // `name(args)`: a function call (arrays come later)
    unary,        // op: "-", "not"
    member,       // text = the field; operands[0] = the record or object
    member_call,  // text = the member; operands[0] = the object; the rest
                  // are the arguments
    index_of,     // `f(x)(i)`: operands[0] = the value, the rest the indexes
    new_object,   // `New Class`: text = the class name
    with_target,  // the object of the enclosing With: `.member` starts here
    type_of,      // `TypeOf operands[0] Is text`
    binary,       // op: "+", "-", "*", "\\", "mod", "=", "<>", "<", ">", "<=",
                  // ">=", "and", "or", "xor", "&"
};

struct Expr final {
    ExprKind kind{ExprKind::integer_literal};
    Position at;
    std::int64_t number{};
    double real{};
    bool long_literal{};
    bool single_literal{};
    bool parenthesized{};  // `(x)`: a value, never a variable passed ByRef
    bool by_value{};       // `ByVal x` written in a call's argument list
    char suffix{};         // '$' after the name of a call (`Date$`, `Left$`)
    std::string text;      // a literal's contents, a name, or an operator
    std::string arg_name;  // `name := value` in a call
    std::vector<ExprPtr>
        operands;  // call arguments, or the operator's operands
};

struct Stmt;
using StmtPtr = std::unique_ptr<Stmt>;

enum class StmtKind {
    align,     // `LSet target = expr` or `RSet`: text = the word
    dim,       // names/types in `declarations`
    assign,    // `text = expr`
    print,     // `Print` of `items`; `newline` tells whether it ends the line
    if_block,  // conditions[i] -> blocks[i]; an extra last block is Else
    for_loop,  // text = variable; expr, limit, step; body
    do_loop,   // condition tested before or after; `until` flips it
    while_loop,
    call,         // a Sub or Function called as a statement
    exit,         // text: "sub", "function", "for", "do"
    select_case,  // expr = subject; cases; body = Case Else when has_else
    const_decl,   // constants
    label,        // text = the label
    go_to,        // text = the label
    on_goto,  // `On n GoTo a, b`: expr = n, text = the labels, comma-separated
    go_sub,   // `GoSub a` (expr null) and `On n GoSub a, b`: as on_goto
    sub_return,   // `Return`: back to the last GoSub
    redim,        // declarations (with bounds); preserve
    on_error,     // text: a label, "0" or "resume next"
    resume,       // text: "", "next" or a label
    erase,        // items: the names (as name expressions)
    set_object,   // `Set target = expr`
    call_member,  // an object's member called as a statement: expr is a
                  // member or member_call
    with_block,   // `With expr`: expr; body
    for_each,     // `For Each text In expr`: body
    engine,       // a statement the shared runtime runs: `text` is the
                  // statement with wfcarg0, wfcarg1, ... for the `items`;
    // `separators` says per item: 'i' read, 'b' read and written back
};

// One test of a Case: a value, a range (`low To high`) or `Is <op> low`.
struct CaseClause final {
    enum class Kind { value, range, relation };
    Kind kind{Kind::value};
    ExprPtr low;
    ExprPtr high;
    std::string op;
};

struct CaseBlock final {
    std::vector<CaseClause> clauses;
    std::vector<StmtPtr> body;
};

struct ConstantDecl final {
    std::string name;  // lower-case
    VbType type{VbType::none};
    std::string type_name;  // `currency` or `date`, when type is variant
    bool type_given{};
    ExprPtr value;
    Position at;
};

// One dimension of an array: `low To high`, or just `high` (low is null).
struct ArrayBound final {
    ExprPtr low;
    ExprPtr high;
};

struct Declaration final {
    std::string name;           // lower-case
    std::string spelling;       // as written (for debuggers, ADR-0013)
    VbType type{VbType::none};  // none: no type given (a Variant)
    bool type_given{};
    std::string type_name;  // the user-defined type, when type is record
    bool is_array{};
    bool is_public{};                // `Public` (a field of a class)
    bool is_new{};                   // `As New Class`
    bool is_static{};                // `Static` inside a procedure
    int fixed_length{};              // `As String * n`
    bool with_events{};              // `WithEvents`: the events of the object
                                     // it holds call this class
    std::vector<ArrayBound> bounds;  // empty for a dynamic array: `Dim a()`
    ExprPtr target;  // ReDim of a field: `ReDim o.Items(1 To 2)`
    Position at;
};

struct Stmt final {
    StmtKind kind{StmtKind::assign};
    Position at;
    std::string text;
    std::vector<Declaration> declarations;
    ExprPtr expr;  // assigned value, loop start, condition, or call
    // The line that closes a loop (`Next`, `Loop`, `Wend`): the code that
    // tests it again is that line's (ADR-0013).
    Position end_at;
    ExprPtr limit;               // For limit
    ExprPtr step;                // For step
    std::vector<ExprPtr> items;  // Print items, or call arguments
    bool newline{true};
    // A label that is not in the first column may be a call (`Bump : Bump`).
    bool maybe_call{};
    // Print: the separator after each item: ' ' (none), ';' or ','.
    std::string separators;
    bool until{};                              // Do ... Until / Loop Until
    bool test_after{};                         // Do ... Loop While/Until
    std::vector<ExprPtr> conditions;           // If / ElseIf
    std::vector<std::vector<StmtPtr>> blocks;  // bodies (the last may be Else)
    bool has_else{};
    std::vector<StmtPtr> body;  // loop body, or Case Else
    ExprPtr target;             // an assignment to a field: `a.b.c = expr`
    std::vector<CaseBlock> cases;
    bool preserve{};  // ReDim Preserve
    std::vector<ConstantDecl> constants;
    bool error_statement{};  // `Error number`, read as Err.Raise
};

struct Parameter final {
    std::string name;
    std::string spelling;                 // as written
    bool is_optional{};                   // `Optional`
    std::shared_ptr<Expr> default_value;  // `= constant`, null for none
    std::string type_name;      // the user-defined type, when type is record
    bool is_array{};            // `name() As Type`: always passed by reference
    VbType type{VbType::none};  // none: no type given (a Variant)
    bool by_value{};
    bool is_param_array{};  // `ParamArray name() As Variant`: the rest
};

// Whether a declaration is an object: `As Object` and the classes of the
// runtime are held as a Variant that keeps the name of the type.
[[nodiscard]] inline bool declares_object(const VbType type,
                                          const std::string& type_name) {
    return type == VbType::object ||
           (type == VbType::variant && !type_name.empty() &&
            type_name != "variant" && type_name != "date" &&
            type_name != "currency" && type_name != "decimal");
}

// Property Get, Let or Set; none for a Sub or a Function.
enum class PropertyKind { none, get, let, set };

struct Procedure final {
    std::string name;  // lower-case
    std::string spelling;
    Position at;
    PropertyKind property{PropertyKind::none};
    bool is_default{};  // `Attribute Name.VB_UserMemId = 0`: the default member
    bool is_function{};
    bool is_public{true};
    bool is_friend{};  // not reached by name at run time
    VbType return_type{VbType::none};
    std::string return_type_name;  // the class, when the type is an object
    bool returns_array{};  // `As Item()`: a Variant that holds the array
    VbType element_type{VbType::none};  // of that array,
    std::string element_type_name;      // and its class or record
    std::vector<Parameter> parameters;
    std::vector<StmtPtr> body;
};

struct FieldDecl final {
    std::string name;      // lower-case
    std::string spelling;  // as written
    VbType type{VbType::none};
    std::string type_name;
    int fixed_length{};              // `String * n`
    bool dynamic{};                  // `Items() As Inner`: dimensioned later
    bool is_array{};                 // a fixed array inside the type
    bool is_new{};                   // `As New Class`
    std::vector<ArrayBound> bounds;  // its one dimension
    Position at;
};

struct TypeDecl final {
    std::string name;      // lower-case
    std::string spelling;  // as written
    std::vector<FieldDecl> fields;
    Position at;
};

struct EnumMember final {
    std::string name;  // lower-case
    ExprPtr value;     // null: the previous value plus one
    Position at;
};

struct EnumDecl final {
    std::string name;  // lower-case
    bool is_public{true};
    std::vector<EnumMember> members;
    Position at;
};

// A routine of a DLL (`Declare Function ... Lib "..."`): the shared runtime
// calls it.
struct DeclareDecl final {
    std::string name;  // lower-case
    bool is_function{};
    VbType return_type{VbType::none};
    Position at;
    std::vector<bool> by_value;  // for each parameter
};

struct Module final {
    std::vector<DeclareDecl> declares;
    std::string name;
    std::vector<EnumDecl> enums;
    std::string display_name;    // the name as written
    bool is_class{};             // a class module: `globals` are its fields
    bool predeclared{};          // `Attribute VB_PredeclaredId = True`
    bool global_namespace{};     // `Attribute VB_GlobalNameSpace = True`
    std::string default_member;  // a field: `Attribute x.VB_VarUserMemId = 0`
    std::vector<std::string> implements;  // `Implements Interface` (lower case)
    bool is_form{};  // a form: names it does not declare are the
                     // form's own (controls, properties)
    std::vector<TypeDecl> types;
    std::vector<ConstantDecl> constants;
    std::vector<Declaration> globals;
    std::vector<Procedure> procedures;
    int option_base{0};          // the lower bound of an array that gives none
    bool option_compare_text{};  // `Option Compare Text`
    bool option_explicit{};      // `Option Explicit`
    // DefInt and the others: the type by first letter (none: Variant).
    std::pair<VbType, std::string> def_types[26];
    // The type suffix a name was first written with, for variables that are
    // never declared.
    std::vector<std::pair<std::string, char>> name_suffixes;
    // The names the text uses as `Module.name`; those that mean something else
    // without the module (ParseOptions::own_names) stand in the tree with
    // kOfModule before them.
    std::vector<std::string> module_references;
};

// Before a name that is meant as the one of a standard module.
inline constexpr std::string_view kOfModule = "wfcmodule.";

struct ParseResult final {
    Module module;
    std::string error;
    Position error_at;
};

}  // namespace wfc::compiler
