// The Interpreter class: VB program state, parsing, and execution.
// Internal to the WFC evaluator; not part of the public API.
// Split out of src/evaluator.cpp; see src/interpreter/README.md.

#ifndef WFC_INTERPRETER_INTERPRETER_HPP
#define WFC_INTERPRETER_INTERPRETER_HPP

#include <functional>

#include "../com_server.hpp"
#include "../large_stack.hpp"
#include "../ui/frm_parser.hpp"
#include "builtin_class_sources.hpp"
#include "debug_hook.hpp"
#include "vb_text.hpp"
#include "wfc/evaluator.hpp"

namespace wfc::detail {

// The VB attributes of a file or folder (vbReadOnly 1, vbHidden 2, vbSystem
// 4, vbDirectory 16, vbArchive 32); nullopt when it does not exist. Outside
// Windows only the read-only bit and vbDirectory are real, and a file has
// vbArchive.
[[nodiscard]] std::optional<int> file_attributes(const std::string& path);
// Sets the read-only, hidden, system and archive bits of `attributes`
// (SetAttr); false when the file does not exist.
bool set_file_attributes(const std::string& path, int attributes);

[[nodiscard]] inline wfc::Evaluation failure(const std::string_view code,
                                             const std::string_view message,
                                             const std::size_t offset) {
    wfc::Evaluation result;
    result.diagnostic = std::string(code) + " at byte " +
                        std::to_string(offset + 1) + ": " +
                        std::string(message);
    result.error_offset = offset;
    return result;
}

// One variable-declaration scope: either the single module-level scope, or
// one procedure call's local scope (its parameters and locally Dim'd
// variables). A procedure call's variable lookups see only its own scope
// and the module scope -- never an enclosing caller's locals -- matching
// VB6's own two-level (module/procedure) scoping, which has no nested
// block scope.
struct Scope {
    std::unordered_map<std::string, Value> variables;
    std::unordered_set<std::string> constants;
    std::unordered_set<std::string> variant_variables;
    std::unordered_set<std::string> object_variables;
    // `Dim x As New Cls` variables: created on first use (and again after
    // `Set x = Nothing`), as VB6 does; of an array, each of its elements.
    std::unordered_set<std::string> auto_new_variables;
    // Only populated for a variable declared `As ClassName` (as opposed to
    // the generic `As Object`, which accepts an instance of any class):
    // maps the variable's name to the lowercased class name Set must match.
    // A generic Object-typed variable (in object_variables but absent here)
    // accepts Nothing or any class's instance.
    std::unordered_map<std::string, std::string> object_class_names;
    // Only meaningful for a procedure-call scope (never the module scope):
    // distinguishes a Function call's frame (Exit Function is valid, and
    // the procedure's own name holds its return value) from a Sub's.
    bool is_function_frame{};
    // REQ-0206: names declared by a `Static` statement within the
    // procedure call this scope belongs to. invoke_definition copies each
    // one's final value back into the owning ProcedureDef's persistent
    // `statics` scope just before this frame is discarded, in the order of
    // their declarations (a value that goes may run a Class_Terminate).
    std::vector<std::string> static_variable_names;
    // The procedure (and object, for a method) this call belongs to: a
    // nested call of the same procedure on the same object shares its
    // Static variables with this frame (REQ-0206).
    const void* static_owner{};
    const void* static_instance{};
    // REQ-0224: names of this call's own Optional Variant parameters,
    // with no explicit default, that the caller did not supply an
    // argument for (bound to Empty instead). Real VB6's `IsMissing` is
    // documented specifically for this one case: a required parameter, a
    // non-Variant Optional parameter, and a Variant Optional parameter
    // that *does* have an explicit default (the default counts as
    // supplied) all bind a real value indistinguishable from a
    // caller-supplied one, so `IsMissing` on those stays the constant
    // `False` this evaluator already answered before this requirement.
    std::unordered_set<std::string> missing_parameter_names;
    // REQ-0238: this frame's `On Error` state. 0 = none, 1 = Resume Next,
    // 2 = GoTo label (on_error_label is the label's source offset).
    int on_error_mode{};
    std::size_t on_error_label{};
    bool in_error_handler{};
    // While an `On Error GoTo` handler runs in the context of the failing
    // statement: set by `Resume` / `Resume Next` (1 = next, 2 = retry).
    int handler_depth{};
    int resume_signal{};
    std::size_t error_resume_next{};
    std::size_t error_retry{};
    // REQ-0248: return offsets of active `GoSub` calls in this frame.
    std::vector<std::size_t> gosub_stack;
    // REQ-0248: `Dim s As String * n` -- name -> fixed length.
    std::unordered_map<std::string, std::size_t> fixed_string_lengths;
};

// The result of looking a variable name up across the (at most two) scopes
// a point of execution can see: the value slot itself, and which Scope
// owns it (so a caller can check that same scope's constants/
// variant_variables/object_variables membership). `value` is null when the
// name isn't declared in either visible scope.
struct VariableLookup {
    Value* value{};
    Scope* scope{};
};

// A parameter of a user-defined Sub/Function: `[ByVal|ByRef] name [As
// Type]`. `type_index` mirrors a `Dim`-declared variable's fixed-type slot
// (see `Interpreter::element_default_for_type`-style dispatch); `is_variant`
// marks a `ByVal`/`ByRef` Variant parameter, which -- like any
// Variant-declared variable -- accepts and retypes to any value.
struct ProcedureParameter {
    std::string name;
    std::size_t type_index{};
    bool is_variant{};
    bool by_val{};
    // `As Object` or `As SomeClassName` (REQ-0228, generalizing what was
    // previously only accepted for a `Property Set` member's own single
    // parameter): accepts an object reference (`Nothing` or an
    // `ObjectInstance`) rather than a fixed scalar type. `class_name` is
    // empty for the generic `As Object` form (any class, or `Nothing`,
    // accepted) or the required class name for `As SomeClassName` (a
    // `Set`-source class mismatch reports `WFC0137`, the same diagnostic
    // a class-typed field/return already reports for the same case).
    bool is_object_reference{};
    std::string class_name;
    // REQ-0206: `Optional [name [As Type] [= default]]`. An omitted
    // trailing argument at the call site binds `default_value` (if
    // `has_default`) or the type's own zero value otherwise. Every
    // parameter after the first Optional one must itself be Optional (or
    // the trailing ParamArray).
    bool is_optional{};
    bool has_default{};
    Value default_value;
    // REQ-0206: `ParamArray name()` -- must be the last parameter,
    // collects every call argument from this position onward into a fresh
    // zero-based array bound to `name`. Mutually exclusive with
    // `is_optional` (a ParamArray has no notion of a single default value).
    bool is_param_array{};
    // REQ-0211: a plain (non-ParamArray) array parameter, `name() As
    // Type`. `type_index` holds the required element type, not the
    // parameter's own type (there is no single `Value` alternative for
    // "array of Long"). Always effectively ByRef: `scan_procedure_
    // parameters` rejects an explicit `ByVal` on an array parameter, since
    // an array is a reference-like value in real VB6 and this evaluator
    // has no other way to alias the caller's array.
    bool is_array_parameter{};
    // REQ-0215: `name() As Variant`/`As Object` -- a Variant-/Object-
    // element array parameter (REQ-0212's element kinds, extended to
    // array parameters). Mutually exclusive with each other and with a
    // fixed `type_index`-checked element type; `type_index` is unused
    // (left at its default) when either is set, since a Variant/Object
    // element array carries its element kind on the `ArrayValue` itself,
    // not via a single fixed type index.
    bool is_variant_array_parameter{};
    bool is_object_array_parameter{};
};

// The type of a parameter or result of a `Declare`d routine.
enum class ExternalType {
    Long,
    Integer,
    Byte,
    Boolean,
    Single,
    Double,
    String,
    Udt,
    Any,
    Variant
};

struct ExternalParameter {
    bool by_val{};
    ExternalType type{ExternalType::Long};
    std::string udt;  // lower-cased user-defined type name
};

// A `Sub`/`Function` declaration found by the module-level pre-scan
// (`Interpreter::scan_procedures`). `body_start`/`body_end` bound the
// statements between the header line and the matching `End Sub`/`End
// Function`; `declaration_end` is where the main top-to-bottom execution
// pass resumes after skipping the whole declaration (parameters aren't
// executed where they're written -- only when called).
struct ProcedureDef {
    std::vector<ProcedureParameter> parameters;
    bool is_function{};
    // `Static Sub|Function|Property`: every local variable keeps its value
    // between calls.
    bool static_locals{};
    std::size_t return_type_index{};
    bool return_is_variant{};
    // A Function/Property Get declared `As Object` or `As SomeClass`
    // (REQ-0205): the call's own name slot holds Nothing or an
    // ObjectInstance, exactly like an Object-typed variable (assignable
    // only via Set). `return_class_name` is empty for the generic
    // `As Object` (any class's instance accepted), or the (lowercased)
    // required class name for `As SomeClass`.
    bool return_is_object{};
    std::string return_class_name;
    // REQ-0216: a `Function` declared `As Type()` returns an array of
    // `Type` (`return_type_index` holds the element type, the same
    // convention `REQ-0211`'s array parameters already use). The return
    // slot starts as an unallocated dynamic array (`Dim`-style), so the
    // body can either assign a whole array to its own name or `ReDim` it
    // directly, both through existing, unmodified array machinery.
    // `Property Get`, `Variant`/`Object`-element, and multi-dimensional
    // array return types remain unsupported; see REQ-0216's Scope.
    bool return_is_array{};
    // REQ-0266: a `Declare` d external routine; calling it raises error 453.
    bool is_external{};
    // The lower-cased export a `Declare ... Alias "name"` binds to; empty when
    // the routine is declared under its own name.
    std::string external_name;
    // REQ-0307: the DLL, the export (original case) and the declared
    // signature, used to call the real routine.
    std::string external_library;
    std::string external_export;
    std::vector<ExternalParameter> external_parameters;
    bool external_signature_known{};
    bool external_has_return{};
    ExternalType external_return{ExternalType::Long};
    std::size_t body_start{};
    std::size_t body_end{};
    std::size_t declaration_end{};
    // REQ-0206: true for a class member (or, parsed but unenforced, a
    // module-level procedure -- see scan_procedures) declared `Private`, or
    // a class member declared with a bare `Dim`/no modifier at all (VB6's
    // own default); false for `Public` or a module-level procedure with no
    // modifier (nothing to restrict access from, since this evaluator has
    // only one standard module). A class member's dot-access sites check
    // this against current_class_def() (see member_accessible).
    bool is_private{};
    // `Friend`: visible inside the project but not part of the class's
    // interface, so `Implements` does not require it.
    bool is_friend{};
    // REQ-0206: `Static name [As Type]` declarations inside this
    // procedure's own body persist their values across separate calls.
    // Storage lives here, on the ProcedureDef itself (found once by
    // scan_procedures/scan_class_body and never moved or erased
    // afterward), rather than in any per-call Scope; `mutable` because
    // every other member function receives its ProcedureDef by const
    // reference. See parse_static_declaration/current_procedure_def_.
    mutable Scope statics;
};

// One `Dim`/`Public`/`Private` field declared at a class module's top level
// (see ClassDef below). `Public` and `Private` fields differ only in
// `is_private` (REQ-0206); a bare `Dim` is implicitly `Private`, matching
// real VB6's own module-level default.
struct ClassFieldDef {
    std::size_t type_index{};
    bool is_variant{};
    bool is_private{};
    // A field declared `As Object` or `As SomeClass` (REQ-0205): the field
    // holds Nothing or an ObjectInstance. `class_name` is empty for the
    // generic `As Object` (any class's instance accepted), or the
    // (lowercased) required class name for `As SomeClass`.
    bool is_object{};
    std::string class_name;
    // `Private WithEvents x As Source`: handlers named `x_Event` run when
    // the referenced object raises that event.
    bool with_events{};
    // `String * n` field: its fixed length (0 for an ordinary String).
    std::size_t fixed_length{};
    // `Private x As New Cls`: created on first use, each element of an array
    // too.
    bool auto_new{};
    // REQ-0251: an array field (`Private items() As Variant`,
    // `Public grid(1 To 3) As Long`). `dimensions` is empty for a dynamic
    // (bound-less) array, which starts unallocated until `ReDim`.
    bool is_array{};
    std::vector<std::pair<Integer, Integer>> dimensions;
};

// The id of a COM interface (a GUID as its bytes; all zero: none).
using ComInterfaceId = std::array<unsigned char, 16>;

// The interface behind a type name of a type library: what a variable of that
// type holds, so what `Set` asks the object for.
struct ComInterface {
    ComInterfaceId id{};
    std::shared_ptr<void> info;  // its ITypeInfo
    bool dispatch{};  // its pointers are an `IDispatch` (dual, dispinterface)
    bool dispatch_only{};  // a dispinterface: it has no other members
};

// A class module's declarations, found by `Interpreter::scan_class_body`
// (mirroring `scan_procedures`' role for the standard module): its own
// source text, field declarations, `Sub`/`Function` methods, and `Property
// Get`/`Let`/`Set` accessors. `source` is a real VB6 class's separate .cls
// file, supplied via `wfc::ClassModuleSource`; a class's members only ever
// see their own instance's fields and their own locals/parameters, never the
// standard module's variables, matching VB6's own module-to-module
// isolation (see REQ-0203's Scope).
struct ClassDef {
    std::string_view source;
    // A form module (REQ-0289): its parsed description and the directory of
    // its .frx file. Its controls are fields of every instance.
    std::shared_ptr<const ui::FrmFile> form;
    std::string form_directory;
    // The original, as-supplied spelling (for TypeName rendering); lookups
    // themselves are keyed by the lowercased name, like every other
    // identifier in this evaluator.
    std::string display_name;
    std::unordered_map<std::string, ClassFieldDef> fields;
    // Field names in declaration order (UDT serialization, Len).
    std::vector<std::string> field_order;
    std::unordered_map<std::string, ProcedureDef> methods;
    std::unordered_map<std::string, ProcedureDef> property_get;
    std::unordered_map<std::string, ProcedureDef> property_let;
    std::unordered_map<std::string, ProcedureDef> property_set;
    // REQ-0233: lowercased names of every class this one `Implements`.
    // An interface is just an ordinary class in real VB6 (there is no
    // separate `Interface` keyword) -- this class must define its own
    // `InterfaceName_MemberName`-named method/property for each member a
    // caller reaches through an interface-typed reference (see
    // `interface_prefixed_member_name`); this evaluator does not verify
    // completeness (that every interface member actually has a matching
    // `InterfaceName_MemberName` counterpart here) at scan time.
    std::vector<std::string> implements;
    // REQ-0241: a `Type ... End Type` user-defined type, modeled as a
    // class whose instances have value semantics.
    bool is_udt{};
    // The class module's own text declares `Option Explicit`.
    bool strict{};
    // A class imported from a referenced type library (REQ-0288): instances
    // are COM objects. `com_clsid` (`{GUID}`) is empty for an interface name.
    bool com_proxy{};
    // The interface (of a coclass, the default one) its variables hold.
    std::shared_ptr<const ComInterface> com_interface;
    // A control or form type name usable in `As` clauses (REQ-0289): the
    // lower-cased class (`textbox`), or `control` / `form` for the generic
    // types.
    std::string native_type;
    std::string com_clsid;
    // `Attribute VB_GlobalNameSpace = True` (REQ-0283): its public members are
    // reachable unqualified.
    bool global_namespace{};
    // REQ-0257: lowercased name of the member marked
    // `Attribute Name.VB_UserMemId = 0` (the class's default member).
    std::string default_member;
    // REQ-0260: `Const` and `Enum` members declared in the class module.
    std::unordered_map<std::string, Value> constants;
    // `Public Event Name(params)` declarations; only `parameters` is used.
    std::unordered_map<std::string, ProcedureDef> events;
};

// The storage backing one live `New ClassName` instance. Reuses Scope for
// field storage (a class instance's fields need exactly the same
// name/value/constants-are-irrelevant/variant-retyping shape a procedure's
// local scope already provides). Held behind a shared_ptr so every
// ObjectInstance Value copy referring to the same instance shares one
// identity, matching VB6 reference-type semantics (`Is`, and mutating a
// field through one reference is visible through another).
//
// Inherits enable_shared_from_this so the `Me` keyword can hand out a new
// ObjectInstance sharing this same instance's ownership (ObjectInstance
// identity, and `Is`, depend on every reference sharing one control block --
// wrapping the raw InstanceData* instance_scopes_ tracks in a *new*
// shared_ptr would create a second, independent control block, leading to a
// double-free once both reached zero).
// Native key/value storage behind the built-in Collection and Dictionary
// classes (reached through the hidden `WfcStore` function): ordered entries
// plus a hash index of the keys.
struct NativeStore {
    std::vector<Value> keys;
    std::vector<Value> values;
    std::unordered_map<std::string, std::size_t>
        index;  // canonical key -> 0-based position
    bool dirty{true};
    bool text_compare{false};
};

class Interpreter;
struct CallArgument;
struct MemberShape;
enum class MemberAccess;
struct FormRuntime;
struct FormSupport;
struct ControlSiteSupport;
struct NativeSupport;

// A failure a native object reports instead of a value.
struct NativeFailure {
    Integer number{};
    std::string description;
    std::string source;  // empty: the project
    std::string help_file;
    Integer help_context{};
};

// An object implemented inside the interpreter rather than in VB source or
// COM -- a form or an intrinsic control (REQ-0289). Member names are
// lower-cased.
struct NativeObject {
    NativeObject() = default;
    NativeObject(const NativeObject&) = delete;
    NativeObject& operator=(const NativeObject&) = delete;
    virtual ~NativeObject() = default;
    [[nodiscard]] virtual std::string type_name() const = 0;
    [[nodiscard]] virtual bool has_member(const std::string& member) const = 0;
    // Property Get or method call. Returns false when there is no such
    // member; sets `failure.number` to report a run-time error.
    [[nodiscard]] virtual bool get(Interpreter& interpreter,
                                   const std::string& member,
                                   std::vector<CallArgument>& arguments,
                                   Value& result, NativeFailure& failure) = 0;
    // Property Let/Set.
    [[nodiscard]] virtual bool put(Interpreter& interpreter,
                                   const std::string& member,
                                   std::vector<CallArgument>& arguments,
                                   const Value& value,
                                   NativeFailure& failure) = 0;
    // The elements `For Each` visits; false when the object is not a
    // collection.
    [[nodiscard]] virtual bool enumerate(Interpreter& interpreter,
                                         std::vector<Value>& items) {
        static_cast<void>(interpreter);
        static_cast<void>(items);
        return false;
    }
    // The default member needs an index (a form, a collection).
    [[nodiscard]] virtual bool default_is_indexed() const { return false; }
    [[nodiscard]] virtual bool is_picture() const { return false; }
    // What the object has under a name ("" is the default member); false when
    // it does not say (member_call.hpp).
    [[nodiscard]] virtual bool member_shape(const std::string& member,
                                            MemberShape& shape) const {
        static_cast<void>(member);
        static_cast<void>(shape);
        return false;
    }
    // Calls exactly the member that `member_shape` described.
    [[nodiscard]] virtual bool call(Interpreter& interpreter,
                                    const std::string& member,
                                    MemberAccess access,
                                    std::vector<CallArgument>& arguments,
                                    const Value* assigned, Value& result,
                                    NativeFailure& failure) {
        static_cast<void>(access);
        return assigned != nullptr
                   ? put(interpreter, member, arguments, *assigned, failure)
                   : get(interpreter, member, arguments, result, failure);
    }
};

// The lower-cased type name of a native object (forms.cpp).
[[nodiscard]] std::string lower_native_type(const InstanceData& instance);

// The global `Forms` collection of loaded forms (forms.cpp).
[[nodiscard]] std::shared_ptr<NativeObject> make_forms_collection();

// The global `Printer` (the default printer) and `Printers` objects
// (REQ-0321; forms.cpp).
[[nodiscard]] Value make_default_printer(Interpreter& in);
[[nodiscard]] std::shared_ptr<NativeObject> make_printers_collection();

// A live COM Automation object (an `IDispatch`), held by an instance created
// with `CreateObject`/`GetObject` or returned by one (REQ-0286). An instance
// stands for one interface of the object: the default one, or the one a
// variable is declared with (`Dim s As IShape`). Calls go to that interface.
struct ComObject {
    explicit ComObject(void* dispatch_pointer) : dispatch(dispatch_pointer) {}
    ComObject(const ComObject&) = delete;
    ComObject& operator=(const ComObject&) = delete;
    ~ComObject();
    // The pointer to the interface. It is an `IDispatch` unless `unknown` is
    // set; then it is an `IUnknown` and `interface_info` calls its members.
    void* dispatch{};
    bool unknown{};
    // The interface, when it is not the default one of the object.
    ComInterfaceId interface_id{};
    // The type information (ITypeInfo) that calls the members when the
    // pointer's own `IDispatch` does not stand for them.
    std::shared_ptr<void> interface_info;
    // The id of the default interface, once it has been asked for.
    std::optional<ComInterfaceId> default_id;
    // The object's IUnknown identity: the wrappers of one interface of a
    // server object share one InstanceData, and `Is` compares this
    // (same_object).
    void* identity{};
    std::shared_ptr<void> wrappers;  // the table of the program it is in
    // Event connection (IConnectionPoint, sink and advise cookie), made when
    // the object is assigned to a WithEvents field.
    void* connection_point{};
    void* event_sink{};
    unsigned long event_cookie{};
    // Lower-cased member name -> DISPID, filled on first use.
    std::unordered_map<std::string, long> dispids;
};

struct InstanceData : std::enable_shared_from_this<InstanceData> {
    std::string class_name;
    // Non-null for a COM object; class_name is then "wfccom".
    std::shared_ptr<ComObject> com;
    // Non-null for a form (alongside its VB members) or an intrinsic
    // control (class_name "wfcnative").
    std::shared_ptr<NativeObject> native;
    std::unique_ptr<NativeStore> store;
    Scope fields;
    // A hook for events raised by this instance (a served COM object).
    std::function<void(const std::string&, const std::vector<CallArgument>&)>
        external_sink;
    // Objects handling this instance's events: the sink instance (weak, so
    // a handler does not keep itself alive through its source) and the
    // WithEvents field name that holds this instance.
    std::vector<std::pair<std::weak_ptr<InstanceData>, std::string>>
        event_sinks;
    // The extender on a form that holds this OCX: its events go there.
    std::weak_ptr<InstanceData> event_site;
    // `Static` locals of this instance's methods (VB6 keeps them per object).
    std::map<const void*, Scope> static_scopes;
    // The compiled object that holds the code of this form (native programs).
    std::shared_ptr<void> compiled;
    // Its Class_Initialize failed: Class_Terminate does not run.
    bool discarded{};
};

// `a Is b`: one object, whichever of its interfaces each reference holds.
[[nodiscard]] inline bool same_object(const ObjectInstance& a,
                                      const ObjectInstance& b) noexcept {
    return a.data == b.data ||
           (a.data != nullptr && b.data != nullptr && a.data->com != nullptr &&
            b.data->com != nullptr && a.data->com->identity != nullptr &&
            a.data->com->identity == b.data->com->identity);
}

// One evaluated call argument. `byref_target` is non-null only when the
// argument's source text was a single bare variable name (nothing else),
// pointing at that variable's slot in whichever scope it was found; a
// ByRef parameter's final value is copied back through this pointer after
// the call returns, matching VB6's default ByRef parameter-passing. Any
// other argument form (a literal, an expression, an array-element access)
// behaves as ByVal even for a ByRef parameter, since there is no
// caller-visible variable for the mutation to reach -- the same outcome a
// real VB6 compiler produces via a discarded temporary.
// The name of the value of a Property Let or Set behind named arguments.
inline constexpr const char* kAssignedValueName = "=";

struct CallArgument {
    Value value;
    Value* byref_target{};
    // REQ-0269: `F(, 7)` -- an omitted argument slot.
    bool omitted{};
    // `ByVal x` written at the call: a routine of a DLL gets the value
    // itself for an `As Any` or ByRef parameter (`ByVal 0&`, a null pointer).
    bool by_value{};
    // `name:=value` (lowercased); empty for a positional argument.
    std::string name{};
    // The target is a variable declared with a fixed scalar type: a Variant
    // parameter does not write its value back to it.
    bool typed_target{};
    // The target is a `String * n`: the text that goes back is cut or padded.
    std::size_t fixed_length{};
    // The target is declared as an object or an array: no Variant that
    // holds one.
    bool declared_target{};
    // Compiled code does not say how the target is declared.
    bool unknown_target{};
    // `arr(i)`, `rec.arr(i)`: the target is an element of this array, at this
    // position of `elements`. A routine of a DLL gets the address of the
    // element, so it reaches the elements after it as well (the VB6 way of
    // handing a buffer to the API: `Call F(bytes(0), n)`).
    ArrayValue* element_array{};
    std::size_t element_index{};
    // A whole array variable passed without a copy: `value` is empty and
    // the elements are still in *byref_target (see parse_call_argument).
    bool lent_array{};
    // The class the target is declared with, when it has one: a COM object
    // that comes back goes into it through that interface.
    std::string target_class{};
    // The target is an array variable (`Dim b() As Byte`), not a Variant that
    // holds an array.
    bool array_target{};
    // An array of compiled code, passed without a copy to a member of
    // compiled code: `value` is its shape (array_shape), and this is the
    // `LentVariant` of native_host.cpp that holds it.
    void* lent_variant{};
};

// What a native program gives the forms of the engine: the code of a form is
// compiled, so its event handlers and public members live outside the engine.
struct NativeHooks {
    virtual ~NativeHooks() = default;
    // A form has been made; it gets its compiled code.
    virtual void form_created(const std::shared_ptr<InstanceData>& form) = 0;
    // Whether the compiled code of the form has a member of this name.
    virtual bool has(InstanceData& form, const std::string& name) = 0;
    // Calls or reads a member (false: there is none). A failure is reported
    // in `failure`; by-reference arguments are written back.
    virtual bool get(InstanceData& form, const std::string& name,
                     std::vector<CallArgument>& arguments, Value& result,
                     NativeFailure& failure) = 0;
    virtual bool put(InstanceData& form, const std::string& name,
                     std::vector<CallArgument>& arguments, const Value& value,
                     NativeFailure& failure) = 0;
    // Makes an object of a compiled class; false when the program has none
    // of this (lower-case) name. The engine hands such an object to a
    // compiled handler that declares the class.
    virtual bool make(const std::string& class_name, Value& result) = 0;
};

// `AddressOf` (callbacks.cpp): a stdcall routine of `arity` whole-number
// arguments that calls `handler(owner, key, arguments, count)`. The same
// owner, key and arity give the same address; empty when none is left. On
// 64-bit Windows the address lies below 2 GB, so a Long holds it.
using CallbackHandler = std::intptr_t (*)(void* owner, const std::string& key,
                                          const std::intptr_t* raw,
                                          std::size_t count);
[[nodiscard]] void* callback_entry(void* owner, CallbackHandler handler,
                                   const std::string& key, std::size_t arity);
void forget_callback_owner(void* owner) noexcept;

class Interpreter final {
public:
    ~Interpreter() {
        forget_callbacks();
        for (auto& [number, file] : files_) {
            if (file.handle != nullptr) {
                std::fclose(file.handle);
            }
        }
    }
    Interpreter(const Interpreter&) = delete;
    Interpreter& operator=(const Interpreter&) = delete;
    // Runs the procedure an `AddressOf` trampoline stands for (callbacks.cpp).
    std::intptr_t run_callback(const std::string& name,
                               const std::intptr_t* raw, std::size_t count);

    explicit Interpreter(const std::string_view source,
                         const bool allow_identifiers = true)
        : source_(source),
          main_source_(source),
          allow_identifiers_(allow_identifiers),
          main_source_data_(source.data()) {}

    Interpreter(const std::string_view source,
                std::vector<wfc::ClassModuleSource> classes,
                const bool allow_identifiers = true)
        : source_(source),
          main_source_(source),
          allow_identifiers_(allow_identifiers),
          main_source_data_(source.data()),
          class_sources_(std::move(classes)) {}

    [[nodiscard]] Scope& current_scope() noexcept;
    [[nodiscard]] Scope& module_scope() noexcept;
    [[nodiscard]] bool in_procedure() const noexcept;

    // Looks `name` up in the current procedure's local scope (if any),
    // then -- while a class member runs -- in that instance's own fields,
    // then in the module scope. A variable of a standard module is not found
    // where the class running has a method or property of that name. No level
    // sees an enclosing caller's locals, matching VB6's module/procedure
    // two-level scoping.
    [[nodiscard]] VariableLookup find_variable(const std::string& name);
    // `As New`: a variable, a field or an element of an array that is used
    // and holds nothing gets its object first (REQ-0203). The declaration
    // says so, not the array: a procedure given the array makes no objects.
    void make_new_object(Value& slot, const std::string& class_name);
    void make_new_field(InstanceData& instance, const std::string& name);
    void make_new_element(ArrayValue& array, std::size_t index);
    // The next argument of a call when it is just the name of a variable that
    // holds an array: its shape (array_shape), and the text is consumed.
    [[nodiscard]] std::optional<Value> parse_array_shape_argument();

    [[nodiscard]] VariableLookup find_variable_raw(const std::string& name);

    // REQ-0237: collects `[Public|Private] Enum Name` type names up front so
    // `As Name` resolves even in procedures scanned before the Enum runs.
    [[nodiscard]] static bool in_with_identifier(const std::string& name);

    // REQ-0265: `Option Explicit` anywhere in the program (main source or a
    // class module) makes undeclared names an error everywhere.
    void scan_option_explicit();
    // Shows what GDI calls made through `Declare` drew on form surfaces.
    void form_refresh_surfaces();
    // The Paint events a call of a DLL caused (UpdateWindow), raised before it
    // returns: how many came before the call. False: a handler failed.
    [[nodiscard]] std::uint64_t form_paints_raised() const;
    [[nodiscard]] bool form_paint_after_call(std::uint64_t before);
    // `Left(s, 1)` in form code is the string function, not the form's Left
    // property: true for that name when an argument list follows.
    [[nodiscard]] bool form_left_is_function(const std::string& name) const;
    [[nodiscard]] bool declare_implicit(const std::string& identifier,
                                        char type_character);

    // `DefInt A-C, X` ... `DefVar`: the default type for undeclared names by
    // first letter. Scanned up front from every module (one program-wide
    // table; a per-module table is not modeled).
    static constexpr std::size_t no_default_type = static_cast<std::size_t>(-1);
    std::array<std::size_t, 26> default_types_ = [] {
        std::array<std::size_t, 26> table{};
        table.fill(static_cast<std::size_t>(-1));
        return table;
    }();

    [[nodiscard]] std::optional<std::size_t> default_type_for(
        const std::string& name) const;

    // A Function/Property Get declared without `As Type`: Variant, or the
    // DefXxx type for its first letter.
    void apply_implicit_return_type(ProcedureDef& definition,
                                    const std::string& name,
                                    const char suffix = '\0') const;

    // Parses one `DefXxx letters` line starting at `text[position]`; returns
    // false if the line is not a Def statement.
    bool apply_deftype_line(const std::string_view line);

    void scan_deftypes();

    void scan_module_names();
    // `Attribute VB_PredeclaredId = True` classes get a global default
    // instance named after the class.
    void register_predeclared_instances();

    void scan_enum_names();

    void scan_enum_names_in(const std::string_view text);

    void set_max_procedure_depth(const std::size_t depth) noexcept;

    // Native stack accounting for deep recursion: `base` is an address near
    // the top of the (downward-growing) stack, `budget` the bytes that may be
    // used before a call reports "Out of stack space".
    void set_stack_budget(const char* const base,
                          const std::size_t budget) noexcept;

    [[nodiscard]] bool stack_nearly_exhausted() const noexcept;

    [[nodiscard]] wfc::Evaluation evaluate();

    // The class module (display name) whose source was executing when the last
    // error was raised; empty for the standard module(s).
    void set_vb_number_spacing(const bool enabled) noexcept;
    void set_option_explicit_ranges(
        std::vector<std::pair<std::size_t, std::size_t>> ranges) {
        per_module_explicit_ = true;
        explicit_ranges_ = std::move(ranges);
    }
    // `Option Compare Text` of single modules (byte ranges of the module
    // source); without it the option is the program's.
    void set_option_compare_text_ranges(
        std::vector<std::pair<std::size_t, std::size_t>> ranges) {
        per_module_compare_ = true;
        compare_text_ranges_ = std::move(ranges);
    }
    void set_app_properties(std::map<std::string, std::string> properties);
    // Delivers an event raised by a COM object to its WithEvents handlers.
    // `names`: the event and its parameters, as the type library spells them.
    void deliver_com_event(InstanceData& source, const std::string& event_name,
                           const std::vector<std::string>& names,
                           std::vector<CallArgument>& arguments);
    void set_startup_form(std::string name) { startup_form_ = std::move(name); }
    void set_ui_script(std::string path) { ui_script_ = std::move(path); }
    void set_exit_after(const long milliseconds) {
        exit_after_ms_ = milliseconds;
    }
    void set_serving(std::string mode, std::string project, const long timeout,
                     std::string typelib = {}) {
        typelib_path_ = std::move(typelib);
        serve_mode_ = std::move(mode);
        project_name_ = std::move(project);
        serve_timeout_ms_ = timeout;
    }
    void set_ui_mode(std::string mode) { ui_mode_ = std::move(mode); }
    void set_fit_screen(const bool on, const double width, const double height,
                        std::string screen) {
        fit_screen_ = on;
        fit_width_ = width;
        fit_height_ = height;
        fit_screen_size_ = std::move(screen);
    }
    void set_screenshot_directory(std::string directory) {
        screenshot_directory_ = std::move(directory);
    }
    void set_resource_file(std::string path) {
        resource_file_ = std::move(path);
    }
    void set_type_libraries(std::vector<std::string> libraries) {
        type_libraries_ = std::move(libraries);
    }

    [[nodiscard]] std::string failing_module_name() const;

    // Scans the program text and the classes (everything before the first
    // statement runs).
    [[nodiscard]] bool initialize_program();
    [[nodiscard]] wfc::Evaluation evaluate_program_text();

    // ADR-0013: the debugger told of every statement and call (null: none).
    void set_debug_hook(DebugHook* hook) noexcept { debug_hook_ = hook; }
    // The program's output so far (`Print`, `Debug.Print`).
    [[nodiscard]] std::string_view program_output() const noexcept {
        return output_;
    }
    [[nodiscard]] std::string_view program_debug_output() const noexcept {
        return debug_output_;
    }
    // While the program is stopped (ADR-0013). `frame` (null: the innermost
    // call) says whose variables an expression sees; the program's position
    // and Err are left as they were. debug_evaluate gives the value as the
    // Immediate window shows it (and its type, when asked), or the reason it
    // failed; debug_execute runs one statement (`x = 5`).
    [[nodiscard]] DebugFrame debug_frame() const;
    [[nodiscard]] bool debug_evaluate(std::string_view expression,
                                      std::string& shown,
                                      const DebugFrame* frame = nullptr,
                                      std::string* type = nullptr);
    [[nodiscard]] bool debug_execute(std::string_view statement,
                                     std::string& message,
                                     const DebugFrame* frame = nullptr);
    [[nodiscard]] std::vector<DebugVariable> debug_locals(
        const DebugFrame& frame) const;
    [[nodiscard]] std::vector<DebugVariable> debug_module_variables() const;
    // The program's forms are in windows that need painting while it is
    // stopped; debug_repaint paints them (no input is taken).
    [[nodiscard]] bool debug_has_windows() const;
    // Module-level names bound to values from elsewhere (a native frame), so
    // debug_evaluate sees them; debug_unbind_all forgets them.
    void debug_bind(const std::string& lowered_name, Value value, bool variant);
    void debug_unbind_all();
    // Undeclared names are errors, not Empty (Option Explicit).
    void debug_strict() noexcept { strict_declarations_ = true; }
    void debug_repaint();
    // The fields or elements of the value of `root` in `frame`, reached
    // through `steps` (members' `step`s); empty when it has none.
    [[nodiscard]] std::vector<DebugVariable> debug_children(
        std::string_view root, const std::vector<std::string>& steps,
        const DebugFrame* frame);
    [[nodiscard]] bool debug_expandable(const Value& value) const;
    [[nodiscard]] std::string debug_display(const Value& value,
                                            int depth) const;
    [[nodiscard]] std::string debug_type(const Value& value) const;

private:
    [[nodiscard]] std::string debug_class_name(
        const std::string& lowered) const;
    [[nodiscard]] std::string debug_variable_type(const Scope& scope,
                                                  const std::string& name,
                                                  const Value& value) const;
    [[nodiscard]] std::vector<DebugVariable> debug_variables(
        const Scope& scope, std::string_view text, std::size_t from,
        std::size_t to) const;
    // Under a debugger, the `Next`, `Loop` or `Wend` that closes a running
    // loop is a statement of its own (each pass stops there when stepping,
    // as in VB6). False ends the program.
    [[nodiscard]] bool debug_loop_end(std::string_view keyword);
    // `Debug.Assert condition` under a debugger.
    [[nodiscard]] bool parse_debug_assert(std::size_t statement_offset);
    // An `On Error` of an active procedure will take a run-time error.
    [[nodiscard]] bool debug_error_handled() const;
    // `Run-time error 'n': text` for the pending error.
    [[nodiscard]] std::string debug_error_message() const;
    [[nodiscard]] static std::string debug_spelling(std::string_view text,
                                                    std::size_t from,
                                                    std::size_t to,
                                                    const std::string& name);

    [[nodiscard]] bool at_end() const noexcept;
    [[nodiscard]] char current() const noexcept;
    [[nodiscard]] char peek(const std::size_t ahead) const noexcept;
    void advance() noexcept;

    void skip_horizontal_whitespace() noexcept;

    [[nodiscard]] bool consume_line_break() noexcept;

    // Skips to the end of the current statement (a ':' or line end outside a
    // string).
    void skip_comment_free_statement_text() noexcept;

    void skip_comment() noexcept;

    void skip_program_leading_trivia() noexcept;

    // Advances past the rest of the current logical line (its content is
    // not this call's concern) and the line break that ends it.
    void skip_rest_of_line() noexcept;

    // Scans forward from the current position (immediately after a
    // procedure's parameter list/return type and its terminating line
    // break) for a line consisting of `End <keyword>` (`keyword` is "sub"
    // or "function"), which is guaranteed to be this procedure's own
    // terminator: VB6 does not allow a Sub/Function to nest another one, so
    // no block-depth tracking is needed, only recognizing "End sub"/"End
    // function" pairs distinct from unrelated "End If"/"End Select"/etc.
    // On success, `body_end` is set to the offset where "End" begins (after
    // any leading blank lines/comments) and the cursor is left right after
    // consuming the terminator's own line break.
    [[nodiscard]] bool skip_to_matching_end(const std::string_view keyword,
                                            std::size_t& body_end);

    // Parses `(` [`ByVal`|`ByRef`] name [`As` Type] {`,` ...} `)` into
    // `definition.parameters`, used by `scan_procedures` for both `Sub` and
    // `Function` declarations.
    // `takes_value`: of a Property Let or Set, whose last parameter is the
    // value and may follow Optional ones.
    [[nodiscard]] bool scan_procedure_parameters(ProcedureDef& definition,
                                                 bool takes_value = false);

    // Returns whether `name` is already used anywhere in `class_def` (as a
    // field, a method, or any Property accessor), regardless of kind --
    // used to reject a field or method name that collides with any existing
    // member. A Property accessor's own duplicate check is narrower (see
    // scan_class_body): Get/Let/Set of the *same* property name are meant
    // to coexist.
    [[nodiscard]] static bool class_member_name_used(const ClassDef& class_def,
                                                     const std::string& name);

    // Parses one already-installed class module source (see scan_classes)
    // top-to-bottom, finding its field declarations, `Sub`/`Function`
    // methods, and `Property Get`/`Let`/`Set` accessors -- mirroring
    // scan_procedures' pre-pass role (locating declarations and body
    // ranges, never executing anything), extended with the field and
    // Property forms a class body can also contain. Unlike a standard
    // module, a class body has no other top-level content at all: no
    // executable statements, since nothing calls a class module's own body
    // directly (see REQ-0203's Scope).
    //
    // A line beginning `Dim` always introduces a field, implicitly
    // `Private` (matching real VB6's own module-level default for a bare
    // `Dim`). A line beginning `Public`/`Private` is ambiguous on its own --
    // `Public x As Long` is a field, `Public Sub Name()` is a method -- so
    // the modifier is consumed first and then either `Property`/`Sub`/
    // `Function` or a field name is looked for (REQ-0206; visibility was
    // entirely unmodeled before it, with every member reachable via `.`
    // regardless of the `Dim`/`Public` keyword written).
    [[nodiscard]] bool scan_class_body(ClassDef& class_def);

    // `[Dim|Public|Private] name [As Type]` -- the keyword itself has
    // already been consumed by scan_class_body, which also determined
    // `is_private`.
    // `Private a As Long, b As String` declares several fields on one line.
    [[nodiscard]] bool scan_class_field_declaration(ClassDef& class_def,
                                                    const bool is_private);

    [[nodiscard]] bool scan_class_field_declarator(ClassDef& class_def,
                                                   const bool is_private,
                                                   bool& more);

    // `Property Get|Let|Set name(...) [As Type] ... End Property` -- the
    // `Property` keyword has already been consumed by scan_class_body,
    // which also determined `is_private`.
    [[nodiscard]] bool scan_class_property_declaration(
        ClassDef& class_def, const bool is_private,
        const std::size_t line_offset);

    // `Sub|Function name(...) [As Type] ... End Sub|Function` -- the
    // `Sub`/`Function` keyword has already been consumed by scan_class_body,
    // which also determined `is_private`.
    [[nodiscard]] bool scan_class_procedure_declaration(
        ClassDef& class_def, const bool is_function, const bool is_private,
        const std::size_t line_offset);

    // Scans every class module source supplied alongside the standard
    // module (see wfc::ClassModuleSource), registering each one's
    // definition in class_definitions_ before the standard module's own
    // scan_procedures/execution begins, so `New ClassName` and `As
    // ClassName` can resolve regardless of textual order between the
    // classes and the module. Temporarily installs each class's own source
    // into source_/offset_ (restored afterward) since ProcedureDef's
    // body_start/body_end offsets are only meaningful against the source
    // they were scanned from -- the same reason call_procedure later swaps
    // source_ back in before running a method/property body.
    //
    // Two passes: the first registers every class's name (and its own
    // source, needed by the second pass) with no member scanning at all, so
    // the second pass -- which actually scans each class's fields/methods/
    // properties, and therefore needs to recognize `As SomeClass`
    // field/return types (REQ-0205) -- sees every class name up front,
    // regardless of which `--class` argument came first. Without this, a
    // class referencing another declared *after* it on the command line
    // would see an unresolved name where a real VB6 project (compiled as a
    // whole) would not.
    // A UDT stored into a Variant (or passed to a Variant parameter) is copied.
    [[nodiscard]] Value copy_if_udt(Value value);

    [[nodiscard]] bool is_udt_class(const std::string& class_name) const;

    // Deep-copies a UDT instance's fields (nested UDT fields get their own
    // fresh copies, matching value semantics).
    [[nodiscard]] std::shared_ptr<InstanceData> clone_udt(
        const InstanceData& source);

    // Gives every UDT instance inside `value` (itself, or the elements of an
    // array) its own copy, so value semantics hold for arrays of UDTs.
    void deep_copy_udt_values(Value& value);

    // `target = source` where both are UDT instances of the same type.
    [[nodiscard]] bool assign_udt(Value& target, const Value& source,
                                  const std::size_t offset);

    // Finds `[Public|Private] Type Name ... End Type` blocks in the main
    // source and registers each as a value-semantics class (REQ-0241).
    void scan_udt_types();
    void scan_udt_types_in(std::string_view text);

    // REQ-0243: registers the built-in Collection when the program mentions
    // it and does not define its own class of that name.
    void scan_builtin_classes();

    // REQ-0257: finds `Attribute Name.VB_UserMemId = 0` in a class source.
    static void scan_default_member(ClassDef& class_def);

    [[nodiscard]] bool scan_classes();
    [[nodiscard]] bool check_interface_completeness();
    // The predeclared instance of a `VB_GlobalNameSpace` class that has a
    // public member `name` (REQ-0283), or nullopt.
    [[nodiscard]] std::optional<Value> global_namespace_instance(
        const std::string& name, bool for_assignment = false);
    // Whether Option Explicit applies at the current position.
    [[nodiscard]] bool strict_here() const;

    // A lightweight pre-pass, run once before the main top-to-bottom
    // execution begins, that finds every module-level `Sub`/`Function`
    // declaration and registers its signature and body range in
    // `procedures_`. This is required because VB6 procedures are callable
    // from anywhere in the module -- including textually before their own
    // declaration -- unlike ordinary statements, which only take effect
    // when execution reaches them. The scan does not parse procedure
    // bodies at all (only searches for the matching "End Sub"/"End
    // Function" line), so a syntax error inside a procedure that is never
    // called is only discovered if/when that procedure is eventually
    // called (a disclosed scope simplification; see REQ-0202's Scope).
    [[nodiscard]] bool scan_procedures();

    // Evaluates the module-level constants and enumerations of the program
    // and its class modules before anything else is scanned: a default value
    // (`Optional n As Long = Start`) and a constant of a class may name them.
    // What cannot be evaluated is left to the statement itself to report.
    void scan_program_constants();

    [[nodiscard]] bool consume_statement_end();

    // `Case x: statement` -- a colon may end the Case line (REQ-0252).
    [[nodiscard]] bool consume_case_line_end();

    // A loop header may be followed by `:` and the first body statement on
    // the same line (`For i = 1 To 3: Print i: Next`).
    [[nodiscard]] bool consume_loop_header_end();

    [[nodiscard]] bool consume_block_line_end();

    [[nodiscard]] bool consume(const char character) noexcept;

    [[nodiscard]] bool consume_keyword(const std::string_view keyword);

    [[nodiscard]] bool consume_keyword_slow(const std::string_view keyword);

    [[nodiscard]] bool at_with_member() const noexcept;
    // `.Member` after a blank: the first argument of `obj.Method .Member`.
    [[nodiscard]] bool at_with_argument() const noexcept;

    [[nodiscard]] std::optional<std::string> parse_identifier(
        char* const type_character = nullptr);

    [[nodiscard]] bool validate_type_character(
        const char type_character, const std::size_t identifier_offset);

    [[nodiscard]] std::size_t type_character_index(
        const char type_character) const;

    // Recognizes one `As Type` keyword (Integer/Long/Double/Single/
    // Currency/String/Boolean/Variant) for a procedure parameter or
    // function return type, mirroring the type keywords `Dim` already
    // accepts. `Object` and array element types are deliberately not
    // included here (see REQ-0202's Scope).
    struct TypeKeywordResult {
        Value default_value;
        bool is_variant{};
    };
    [[nodiscard]] std::optional<TypeKeywordResult> parse_type_keyword();

    // A field's or a Function/Property Get return's resolved type (REQ-0205):
    // one of parse_type_keyword's eight scalars, the generic `Object`
    // (`is_object` true, `class_name` empty), or a known class name
    // (`is_object` true, `class_name` set). Exactly one of `is_variant`/
    // `is_object` is ever true, or neither (a plain scalar).
    struct ResolvedType {
        std::size_t type_index{};
        bool is_variant{};
        bool is_object{};
        std::string class_name;
    };

    // Resolves the `Type` keyword sequence immediately following an already-
    // consumed `As` for a class field or a Function/Property Get return
    // type. Returns nullopt without reporting an error when nothing matches
    // (leaving offset_ at the unconsumed type token), so each caller can
    // report its own "expected ..." message listing exactly the forms it
    // accepts.
    [[nodiscard]] std::optional<ResolvedType>
    parse_scalar_object_or_class_type();

    // Checks for a trailing `()` immediately after a `Function`'s own
    // return type (REQ-0216: `As Type()` returns an array of `Type`),
    // shared by the module-level and class-method Function return-type
    // parsing sites (not `Property Get`, which does not support an array
    // return type). Returns `false` with `offset_` unchanged when no `(`
    // follows (an ordinary scalar return type); returns `nullopt` (a
    // reported error) for a `Variant`/`Object`/class-typed `type_result`,
    // or a malformed `(...)` -- an array return type must be a fixed
    // scalar, matching an array-typed parameter's own restriction
    // (REQ-0211).
    [[nodiscard]] std::optional<bool> parse_function_array_return_marker(
        const ResolvedType& type_result, const std::size_t type_offset);

    [[nodiscard]] bool type_character_matches(
        const Value& value, const char type_character,
        const std::size_t identifier_offset);

    // An object reference used where a value is expected stands for its class's
    // default member (`Attribute Name.VB_UserMemId = 0`): `s = obj`, `"x" &
    // obj`, `Print obj`. Replaces `value` with that member's result; leaves it
    // unchanged (returning true) when it is not an instance of a class with a
    // default member. Returns false only after the default member itself
    // failed.
    [[nodiscard]] bool resolve_default_value(Value& value,
                                             const std::size_t offset);

    // The value a Let (an assignment without Set) to a Variant takes: an
    // object gives its default member, once. Nothing raises 91, an object
    // without a default member 438, one that needs arguments 449 or 450.
    [[nodiscard]] bool let_value(Value& value, const std::size_t offset);

    // The same for an operand or an argument that has to be a value. For
    // `from_variant`, Nothing in a Variant is error 13: the arithmetic
    // operators and & take it for no value at all.
    [[nodiscard]] bool operand_value(Value& value, const std::size_t offset,
                                     const bool from_variant = false);
    [[nodiscard]] static bool is_library_collection(
        const std::string& class_name);

    // Attempt Integer/Long/Single/Double/Currency widening or checked
    // narrowing so `value` matches `target_index`. Leaves `value` unchanged,
    // and returns true, when no numeric conversion applies (including when it
    // already matches) -- the caller still compares `value->index()` against
    // `target_index` afterward, since a non-numeric mismatch (e.g. a String
    // assigned to a Double target) is not this function's concern. Returns
    // false only after reporting WFC0009 for a narrowing conversion whose
    // result does not fit the target type.
    // REQ-0270: VB6's implicit scalar assignment conversions -- numeric <->
    // numeric (round half to even, overflow is error 6), Boolean <-> number,
    // numeric String -> number (non-numeric is error 13), number/Boolean/Date
    // -> String, Empty -> the target's zero. Leaves `value` untouched when the
    // pair is not a scalar conversion (the caller reports the mismatch).
    [[nodiscard]] bool implicit_scalar_conversion(
        Value& value, const std::size_t target_index, const std::size_t offset);

    [[nodiscard]] bool coerce_numeric_value(Value& value,
                                            const std::size_t target_index,
                                            const std::size_t offset);

    [[nodiscard]] static std::string vb_error_description(const Integer number);
    // The message that Error(n) and Err.Raise n give: that of the runtime.
    [[nodiscard]] static std::string runtime_error_message(
        const Integer number);

    // The VB error number a failed statement's diagnostic stands for, or 0
    // when it is not a catchable runtime error (a syntax/semantic error).
    [[nodiscard]] Integer runtime_error_number() const;

    // Moves offset_ to the end of the current statement (a ':' or line
    // break outside a string literal), without consuming it.
    void skip_to_statement_end() noexcept;

    // REQ-0238: applies the frame's `On Error` mode to a statement that just
    // failed with a runtime error. Returns true when the error was absorbed
    // (Resume Next) or converted into a pending jump to the handler label.
    [[nodiscard]] bool recover_runtime_error(const std::size_t statement_start);

    [[nodiscard]] bool parse_statement();

    [[nodiscard]] bool parse_statement_once();

    // After a statement sequence failed with a pending jump, transfers
    // control to the jump target. Returns false when no jump is pending.
    [[nodiscard]] bool take_pending_jump();
    // Runs the GoSub routine at `target` until its Return, then goes on
    // at the statement after the GoSub (the current offset), whatever
    // block the GoSub stands in.
    [[nodiscard]] bool run_gosub(std::size_t target);

    // Offset of the `label:` line inside the current procedure (or the
    // whole program at module level), or npos.
    [[nodiscard]] std::size_t find_label(const std::string& label) const;

    // A label operand: an identifier or a line number.
    [[nodiscard]] std::optional<std::string> parse_label_name();

    [[nodiscard]] bool in_procedure_body() const noexcept;

    // `On Error ...`, `Resume ...`, `GoTo label`, `label:` and `Err.Raise`/
    // `Err.Clear` (REQ-0238). Returns nullopt when the statement is none of
    // these (offset_ unchanged).
    [[nodiscard]] std::optional<bool> parse_error_handling_statement(
        const std::size_t statement_offset, const bool allow_label = true);

    [[nodiscard]] bool parse_statement_core();

    // `[Let] name ...`: an assignment, array/member write, or a bare call.
    [[nodiscard]] bool parse_identifier_statement(
        const std::size_t statement_offset);

    // ---- File I/O (REQ-0245) ---------------------------------------------

    struct OpenFile {
        std::FILE* handle{};
        int mode{};  // 1 = Input, 2 = Output, 3 = Append, 4 = Binary, 5 =
                     // Random
        long record_length{128};
        std::string path;  // normalized, for the already-open check
        bool shared{};     // opened with the Shared clause
        long width{};      // Width # line width; 0 = unlimited
        long column{};     // characters written on the current line
        bool hit_end{};    // the last Get found the end of the file
    };

    // The print column after writing `c` to a file, as Visual Basic 6
    // counts it: a CR returns to column 0, an LF leaves the column where it
    // is, and any other character moves one column on.
    static void advance_print_column(long& column, const char c) {
        if (c == '\r') {
            column = 0;
        } else if (c != '\n') {
            ++column;
        }
    }

    [[nodiscard]] static std::FILE* open_file(const std::string& path,
                                              const char* mode);

    [[nodiscard]] static std::string environment_variable(
        const std::string& name);

    // The Err object forgets its error (Err.Clear, On Error, Resume).
    void reset_err_object();
    [[nodiscard]] bool raise_runtime(const Integer number,
                                     const std::string& description,
                                     const std::size_t offset);
    // Err.Source of an error that names no other: the project.
    [[nodiscard]] const std::string& program_name() const;
    // The error of a call that failed, with the source and help it names.
    template <typename Failure>
    [[nodiscard]] bool raise_failure(const Failure& failure,
                                     const std::size_t offset) {
        static_cast<void>(
            raise_runtime(failure.number, failure.description, offset));
        if (!failure.source.empty()) {
            err_source_ = failure.source;
        }
        err_help_file_ = failure.help_file;
        err_help_context_ = failure.help_context;
        return false;
    }
    // The `Date = x` and `Time = x` statements: set the system clock's
    // date or time of day from x.
    [[nodiscard]] bool set_system_clock(bool date_part, const Value& value,
                                        std::size_t offset);

    [[nodiscard]] OpenFile* find_open_file(const Integer number,
                                           const std::size_t offset);

    [[nodiscard]] bool write_to_file(const Integer number,
                                     const std::string& text,
                                     const std::size_t offset);

    // Reads one line (without the terminator) into `line`; false at EOF.
    [[nodiscard]] static bool read_file_line(std::FILE* handle,
                                             std::string& line);

    [[nodiscard]] static bool file_at_eof(std::FILE* handle);

    // Reads one `Input #` field: a quoted string or a run up to ',' / newline.
    // Print # with a Width: an item that does not fit on the line starts a
    // new one (`starts` are the positions of the items in `text`).
    [[nodiscard]] bool write_print_items(Integer number,
                                         const std::string& text,
                                         const std::vector<std::size_t>& starts,
                                         bool newline, std::size_t offset);
    [[nodiscard]] static bool read_input_field(std::FILE* handle,
                                               std::string& token, bool& quoted,
                                               bool numeric_target);

    [[nodiscard]] bool store_input_token(Value& target, const bool is_variant,
                                         const std::string& token,
                                         const bool quoted,
                                         const std::size_t offset);

    [[nodiscard]] std::string write_item_text(const Value& value);

    [[nodiscard]] bool parse_hash_file_number(Integer& number);

    // `Mid[$](var, start[, length]) = expression` (REQ-0246): overwrites part
    // of a String variable in place, never changing its length.
    [[nodiscard]] std::optional<bool> parse_mid_statement(
        const std::size_t statement_offset);

    // Positions a Binary/Random file for `Get`/`Put`/`Seek` (1-based
    // `position`).
    static void seek_record(OpenFile& file, const long position);

    // `Get|Put [#]n, [position], variable` and `Seek [#]n, position`.
    struct LValue {
        Value* ptr{};
        std::size_t fixed{};
        bool variant{};   // a Variant variable: Get/Put carry a type tag
        bool any_type{};  // a Variant, also as an element or a field
        std::string class_name{};  // the declared class of an object
        // A field reached through an object, not one of a variable's own
        // record: a ByRef parameter gets its value only.
        bool of_object{};
        // For an argument: the objects on the way to a field of an object,
        // kept only until its value is taken.
        bool for_argument{};
        std::vector<Value> owners{};
        // `arr(i)`, `rec.arr(i)`: the array and the position in `elements`.
        ArrayValue* array{};
        std::size_t index{};
    };

    // `name`, `name(i, ...)`, `.field` chains: a storage location for Get.
    [[nodiscard]] bool parse_lvalue_path(LValue& result);

    [[nodiscard]] std::optional<bool> parse_binary_statement(
        const std::size_t statement_offset);

    [[nodiscard]] std::optional<bool> parse_file_statement(
        const std::size_t statement_offset);

    [[nodiscard]] static bool is_file_function_name(
        const std::string_view name);

    [[nodiscard]] std::optional<Value> evaluate_file_function(
        const std::string_view name, std::vector<Value>& arguments,
        const std::size_t offset);

    // Consumes `#n,` (file number) when present; `file_number` < 0 means
    // "standard output". A `#` followed by digits and a comma is a file
    // number, anything else (`Print #1/1/2000#`) is an expression.
    [[nodiscard]] bool parse_file_number_prefix(Integer& file_number,
                                                bool& found);

    [[nodiscard]] bool at_statement_end() const noexcept;

    // `Print [#n,] item [; | , item ...] [;]` -- `;` joins, `,` advances to
    // the next 14-column zone, a trailing separator suppresses the newline,
    // `Spc(n)` and `Tab(n)` pad (REQ-0245).
    [[nodiscard]] bool parse_print_statement();

    // The statements of the PDS text screen (ADR-0011, pds_statements.cpp):
    // CLS, LOCATE, COLOR, WIDTH and VIEW PRINT outside form code. nullopt
    // when the statement is not one of them (the offset is left alone).
    [[nodiscard]] std::optional<bool> parse_pds_statement(
        std::size_t statement_offset);
    // INPUT and LINE INPUT from the keyboard (no `#`): the prompt, the line
    // editor, "Redo from start". nullopt when the statement is not one.
    [[nodiscard]] std::optional<bool> parse_pds_input_statement(
        std::size_t statement_offset);
    // The variables of an INPUT: where each one is and whether it is a
    // Variant. Empty `targets` and false on a parse error.
    // SLEEP, SOUND, PLAY and KEY (ON, OFF, LIST, n, text$); `start` is the
    // offset of the word, for a KEY that turns out not to be the statement.
    [[nodiscard]] std::optional<bool> parse_pds_sound_statement(
        std::string_view word, std::size_t start, std::size_t statement_offset);
    // WRITE without # (after the word).
    [[nodiscard]] bool parse_pds_write_statement();
    // A number for SOUND and SLEEP; error 13 for a String.
    [[nodiscard]] std::optional<double> pds_number(const Value& value,
                                                   std::size_t offset);
    // ON KEY(n) GOSUB label | 0 (after ON); nullopt when the statement is
    // another ON. KEY(n) ON | OFF | STOP (after KEY); nullopt when `key(n)`
    // is something else (an array).
    [[nodiscard]] std::optional<bool> parse_on_key_statement(
        std::size_t statement_offset);
    [[nodiscard]] std::optional<bool> parse_key_trap_statement(
        std::size_t start, std::size_t statement_offset);
    // Runs the handlers of the key events that are waiting.
    [[nodiscard]] bool run_key_events();
    [[nodiscard]] bool parse_pds_input_targets(
        std::vector<std::pair<Value*, bool>>& targets);
    // `[a] [, [b] ...]`: the arguments of a PDS statement, each left out or
    // a whole number (rounded as BASIC does).
    [[nodiscard]] bool parse_pds_arguments(
        std::vector<std::optional<int>>& arguments);
    [[nodiscard]] std::optional<int> pds_integer(const Value& value,
                                                 std::size_t offset);
    [[nodiscard]] bool at_pds_statement_end();
    // Raises the BASIC error a statement of the screen reported.
    [[nodiscard]] bool pds_error(int number, std::size_t offset);

    [[nodiscard]] bool parse_randomize_statement(
        const std::size_t statement_offset);

    [[nodiscard]] bool parse_option_statement(
        const std::size_t statement_offset);

    [[nodiscard]] bool parse_exit_statement(const std::size_t statement_offset);

    [[nodiscard]] bool control_exit_requested() const noexcept;

    [[nodiscard]] bool parse_if_statement();

    // REQ-0271: `If c Then a : b Else c : d` -- colon-separated statements
    // after Then / Else all belong to that branch.
    [[nodiscard]] bool parse_inline_statement_list();

    [[nodiscard]] bool parse_block_if_statement(const bool enclosing_execution,
                                                const bool condition);

    [[nodiscard]] bool parse_while_statement();

    // `Type Name ... End Type` was registered as a class by scan_udt_types
    // (REQ-0241); at run time the block is just skipped.
    [[nodiscard]] bool parse_type_statement_skip(
        const std::size_t statement_offset);

    // `Enum Name` ... `End Enum` (REQ-0237): each member becomes a Long
    // module constant; `As Name` is accepted wherever `As Long` is.
    [[nodiscard]] bool parse_enum_statement(const std::size_t statement_offset);

    // `With expr ... End With` (REQ-0236): the object is held in a hidden
    // variable named "with.N" (un-spellable in source), and parse_identifier
    // yields that name for a leading `.member`.
    [[nodiscard]] bool parse_with_statement(const std::size_t statement_offset);

    // REQ-0252: offset of the line that closes the innermost loop
    // (`Loop`/`Next`/`Wend`) enclosing `from`, scanning forward with simple
    // nesting counts; npos when none is found.
    [[nodiscard]] std::size_t find_loop_end(const std::size_t from) const;

    // A pending `GoTo`/`GoSub`/`Resume` jump whose label lies inside the loop
    // body currently being parsed is taken in place, keeping the block
    // context (`GoTo skip` ... `skip:` ... `Next`).
    [[nodiscard]] bool take_local_jump(const std::size_t body_start,
                                       const std::size_t statement_start);

    [[nodiscard]] bool parse_while_body(std::size_t& continuation_offset);

    [[nodiscard]] bool parse_do_statement();

    [[nodiscard]] bool parse_posttest_do_statement(
        const bool enclosing_execution);

    [[nodiscard]] bool parse_do_body(std::size_t& continuation_offset);

    [[nodiscard]] bool parse_for_statement();

    [[nodiscard]] bool parse_for_body(const std::string_view identifier,
                                      std::size_t& continuation_offset);

    // `For Each identifier In arrayExpr ... Next [identifier]` (REQ-0209).
    // Only an array is an iterable collection in this evaluator (no other
    // collection type exists yet). The control variable must already be
    // declared: a Variant control variable retypes to each element in
    // turn, the same as any Variant assignment; a fixed-type one requires
    // the array's element type to match exactly, using the same
    // widening/narrowing and type-mismatch rules as an ordinary scalar
    // assignment. Iterates over a snapshot of the array taken once at loop
    // entry, so a `ReDim` inside the loop body cannot affect the ongoing
    // iteration (a disclosed simplification: real VB6 disallows `ReDim`ing
    // an array that is the subject of an active `For Each` at all). An
    // unallocated dynamic array (REQ-0207) iterates zero times, the same as
    // any other empty array -- reasoned by analogy with a zero-length
    // `ParamArray`, not independently verified against the reference
    // runtime for this specific case (see Scope).
    [[nodiscard]] bool parse_for_each_statement();

    [[nodiscard]] bool parse_select_statement();

    // Bare `Name [args]` call statement (see the REQ-0217 notes where this is
    // used); nullopt when the statement is not such a call.
    struct ParenGroup {
        bool ends_statement{};  // `( ... )` is balanced and ends the statement
        bool is_list{};         // empty, or has a top-level comma
        bool continues{};       // a member, an index or an assignment follows
    };

    [[nodiscard]] ParenGroup scan_statement_paren_group(
        const std::size_t open_offset) const;

    // Whether the parenthesis here starts the first argument of a method call
    // without a list in parentheses: `obj.Method (a) + 1, b`, and, for
    // `alone`, `obj.Method (a)`, which passes the value of `a`.
    [[nodiscard]] bool paren_opens_argument(const std::size_t open_offset,
                                            const bool alone = false) const;

    [[nodiscard]] std::optional<bool> parse_bare_call(
        const std::string& identifier, const std::size_t identifier_offset,
        const char type_character, const bool has_let);

    // One statement of a single-line `If` branch; a runtime error in it is
    // handled by the frame's `On Error` mode like any other statement.
    [[nodiscard]] bool parse_inline_statement();

    [[nodiscard]] bool parse_inline_statement_core();

    // `Static name [As Type]` inside a Sub/Function/Property body
    // (REQ-0206): unlike an ordinary local `Dim`, the variable's value
    // survives from one call to the next. Storage lives on the currently
    // executing procedure's own ProcedureDef (`current_procedure_def_->
    // statics`, found once by scan_procedures/scan_class_body and never
    // moved afterward) rather than in this call's transient Scope;
    // invoke_definition copies the frame's final value back into that
    // persistent storage just before discarding the frame. Scoped to
    // scalar/Variant types only for this first increment -- no arrays, no
    // `Object`/class types (a Static array or object reference would need
    // the same persistent-storage treatment `ArrayValue`/`ObjectInstance`
    // do not yet have outside a Scope's ordinary variables map).
    [[nodiscard]] bool parse_static_declaration(
        const std::size_t statement_offset);

    [[nodiscard]] bool parse_single_static_declaration(
        const std::size_t statement_offset);

    // Parses a comma-separated list of fixed-size array bounds (`<bound>`
    // or `<lower> To <upper>`, REQ-0201/REQ-0210), with the opening `(`
    // already consumed, through and including the closing `)`. Shared by
    // `Dim`'s own fixed-size array form (`parse_declaration`) and
    // `Static`'s array form (REQ-0231, `parse_static_declaration`) --
    // `Static` never has a dynamic (bound-less/comma-only) form at all
    // (real VB6 requires every `Static` array's bounds to be fixed at
    // declaration time, with no `ReDim` counterpart), so this covers the
    // one shape both need, without `parse_declaration`'s own additional
    // dynamic-array detection ahead of it.
    [[nodiscard]] std::optional<std::vector<std::pair<Integer, Integer>>>
    parse_fixed_array_bounds(const std::size_t identifier_offset);

    // REQ-0248: `Dim a As Long, b As String` -- one declarator at a time.
    [[nodiscard]] bool parse_declaration();

    [[nodiscard]] bool parse_single_declaration();

    // `ReDim [Preserve] identifier(<bound>, ...)` (REQ-0207, extended to
    // multiple comma-separated bounds by REQ-0219). Unlike `Dim`, `ReDim`
    // is an ordinary executable statement, not a declaration: it targets
    // a variable already declared `Dim identifier()`/`Dim identifier(,
    // ...)` (a dynamic array, `ArrayValue.is_dynamic`), reallocating it to
    // the new bounds. `ReDim` never carries an `As Type` clause -- the
    // element type is fixed by the original `Dim` and remembered on the
    // array itself (`element_type_index`). The array's *dimension count*,
    // once fixed (by a comma-only `Dim`, or by an earlier `ReDim`), never
    // changes again -- only bounds do; every `ReDim` after the first must
    // name the same number of dimensions. `Preserve` on a multi-
    // dimensional array may only change the *last* dimension's bounds
    // (matching real VB6); every other dimension must keep its exact
    // current bounds. `Preserve` copies every element whose absolute
    // index survives into the new last-dimension range from the old
    // array; without it (or before the array's first `ReDim`), every slot
    // is reset to the element type's default value.
    [[nodiscard]] bool parse_redim_statement();

    [[nodiscard]] bool parse_redim_declarator(const bool preserve);

    // `Erase identifier[, identifier...]` (REQ-0208). For a fixed-size
    // array, resets every element to the declared type's default value
    // (the array stays allocated at its original bounds). For a dynamic
    // array, deallocates it entirely -- as if it had never been `ReDim`'d
    // -- matching real VB6's differing `Erase` behavior for the two array
    // kinds.
    [[nodiscard]] bool parse_erase_statement();

    [[nodiscard]] bool parse_constant_declaration();

    [[nodiscard]] bool parse_single_constant_declaration();

    enum class AppendOutcome { not_applicable, done, failed };

    // `s = s & expr [& expr...]` extends the variable's string in place instead
    // of building and copying a new string each time (quadratic in loops that
    // accumulate text). Used only when the rest of the statement is a plain
    // concatenation of side-effect-free operands.
    [[nodiscard]] bool append_statement_eligible(const std::string& identifier);

    [[nodiscard]] AppendOutcome try_append_assignment(
        const std::string& identifier, std::string& target);

    // Whether the parenthesised group opening at `open_offset` is followed by
    // `next`.
    [[nodiscard]] bool paren_followed_by(std::size_t open_offset,
                                         char next) const noexcept;

    // The rest of `c(1)(0) = x` or `c(1).Prop = x`, from the second '(' or the
    // '.' on, for the object or array `c(1)` gave. The elements of an array are
    // written in a copy, as in VB6.
    [[nodiscard]] bool assign_through(Value base, std::size_t offset);

    // The same after `Set`; an array in `base` is changed where it is (one
    // declared `As New` if `as_new`). The
    // second one takes a value of its own, which ends with the statement.
    [[nodiscard]] bool set_through(Value& base, std::size_t offset,
                                   bool as_new = false);
    [[nodiscard]] bool set_in_copy(Value base, std::size_t offset);

    std::size_t chain_counter_{};

    // Whether `identifier` is the name of the function (or Property Get)
    // running now: bare, it is the result the function returns; with a list,
    // `Name(...)`, it calls the function again, as in VB6.
    [[nodiscard]] bool is_own_function_name(const std::string& identifier);

    // Whether `identifier` is no variable but a procedure of the program or of
    // the class running.
    [[nodiscard]] bool names_function(const std::string& identifier);

    // Whether `identifier`, just read and not a variable, names a function
    // of the program (or of the class running) whose result the statement
    // goes on to use: `Made.Add 5`, `Made(1).Prop = x`.
    [[nodiscard]] bool starts_function_member_chain(
        const std::string& identifier);

    // `Made.Add 5` / `Made(1).Prop = x` / `Let Made.Prop = x`: calls the
    // function that starts at `identifier_offset`, then runs the rest of the
    // statement on the object it returned. Nothing when the statement has
    // another shape.
    [[nodiscard]] std::optional<bool> parse_function_member_statement(
        const std::string& identifier, std::size_t identifier_offset,
        char type_character);

    // Calls the function that starts at `identifier_offset` and leaves the
    // source at the '.' after the call; the object it returned (Nothing when
    // the code does not run).
    [[nodiscard]] std::optional<Value> function_member_base(
        std::size_t identifier_offset);

    [[nodiscard]] bool parse_assignment(std::string identifier,
                                        const char type_character = '\0');

    // Assigns an object reference into `target`, the way `Set` always does:
    // `source` must itself be Nothing or a live instance (`WFC0106`
    // otherwise), and, when `declared_class_name` is non-empty (a `Dim`/
    // field declared `As ClassName` rather than the generic `As Object`),
    // an `ObjectInstance` source's own class must match it exactly
    // (`WFC0137`). Shared by parse_set_statement (a plain variable target)
    // and parse_member_set_assignment's plain-field-target branch (a
    // class-typed or `As Object` field with no Property Set accessor,
    // under REQ-0205).
    // REQ-0233: whether an instance of `actual_class_name` may be used
    // wherever `declared_class_name` is required -- either directly (the
    // same class) or because `actual_class_name`'s own class `Implements`
    // `declared_class_name` (an interface is just an ordinary class in
    // real VB6; any class it names in an `Implements` statement is one
    // this check accepts in its place). Shared by every "does this Set
    // source/argument match the declared class" check, so a class-typed
    // target/parameter accepts an implementing instance the same way it
    // already accepts an exact match.
    [[nodiscard]] bool class_satisfies(
        const std::string& actual_class_name,
        const std::string& declared_class_name) const;

    [[nodiscard]] bool set_takes(const Value& value, const std::size_t offset);
    // `in_variant`: the array is the value of a Variant, not a declared one.
    // `as_new`: it is declared `As New`.
    [[nodiscard]] bool parse_set_element(ArrayValue& array,
                                         const std::size_t identifier_offset,
                                         bool in_variant, bool as_new);
    // Whether a variable of the declared class can hold the object.
    [[nodiscard]] bool object_fits(
        const Value& value, const std::string& declared_class_name) const;
    // Makes an object the one such a variable holds, or raises error 13.
    [[nodiscard]] bool object_to_class(Value& value,
                                       const std::string& declared_class_name,
                                       const std::size_t offset);
    [[nodiscard]] bool assign_object_reference(
        Value& target, const std::string& declared_class_name, Value source,
        const std::size_t offset);

    // Parses the remainder of a Property Let/Set-routed assignment once
    // `definition` has already been resolved: an optional parenthesized
    // index-argument list (an indexed property -- `Property Let/Set
    // Name(index [, ...], value)`, `Property Get Name(index [, ...]) As
    // Type`; see REQ-0205), the assignment operator, and the value
    // expression, then invokes `definition` with the index arguments
    // followed by the value as its final argument. Shared by an
    // unqualified sibling write (parse_assignment), `obj.Prop[(args)] =
    // expr` (parse_member_assignment), and `Set obj.Prop[(args)] = expr`
    // (parse_member_set_assignment).
    [[nodiscard]] bool invoke_property_let_or_set(
        InstanceData& instance, const ClassDef& class_def,
        const ProcedureDef& definition, const std::string& property_name,
        const std::size_t property_offset);

    // `Set obj.Prop = expression` assigns through a Property Set accessor
    // when the class declares one for `Prop`; otherwise, for a class-typed
    // or `As Object` field with no accessor, directly to that field (see
    // REQ-0205 -- a plain, non-object field has no `Set` target at all,
    // since it is always read/written through ordinary `=`). `base` is the
    // already-evaluated object reference the member is accessed on; its
    // own '.' has already been consumed.
    [[nodiscard]] bool parse_member_set_assignment(
        const Value base, const std::size_t base_offset,
        const std::string& via_interface_class = {});

    // `Set identifier = expression` is the only legal way to assign an
    // object reference (see REQ-0200): the target must be a fixed
    // `Object`-typed (or `As ClassName`-typed) variable or a `Variant`-
    // declared one, and the source expression must itself be an object
    // reference -- `Nothing`, or (since REQ-0203) a live `New`-produced
    // instance. A target declared `As ClassName` (as opposed to the generic
    // `As Object`) additionally requires the source instance's own class to
    // match exactly (this evaluator has no class hierarchy/interfaces, so
    // "match" is always exact identity, not a compatible-supertype check).
    [[nodiscard]] bool parse_set_statement();

    // A COM object on its way into a variable, parameter or element of class
    // `class_name`: when that is an interface of a referenced type library,
    // `value` becomes the object's reference to that interface (error 13 when
    // it lacks it). Anything else stays as it is.
    [[nodiscard]] bool com_to_class(Value& value, const std::string& class_name,
                                    std::size_t offset);
    // The same without the error: false when it lacks the interface.
    [[nodiscard]] bool com_cast(Value& value,
                                const std::string& class_name) const;
    // Whether the COM object has the interface `class_name` stands for (true
    // when the name says nothing about interfaces).
    [[nodiscard]] bool com_has_interface(const InstanceData& instance,
                                         const std::string& class_name) const;
    // `Set field = x` on an instance's field: like assign_object_reference,
    // but a WithEvents field also moves the instance's event subscription
    // from the old referent to the new one.
    [[nodiscard]] bool assign_field_reference(
        InstanceData& owner, const std::string& field_name, Value& slot,
        const std::string& declared_class_name, Value source,
        const std::size_t offset);

    // `RaiseEvent Name[(args)]`: runs every subscribed `field_Name` handler.
    [[nodiscard]] bool parse_raise_event_statement(
        const std::size_t statement_offset);

    // `identifier.member = expression` writes through a Property Let
    // accessor when the class declares one for `member`, otherwise directly
    // to that instance field. `base` is the already-evaluated object
    // reference the member is accessed on; its own '.' has already been
    // consumed.
    // `forced_member`: the member to write is already known (the default
    // member of `Dest = value`), so no name is read from the source.
    [[nodiscard]] bool parse_member_assignment(
        const Value base, const std::size_t base_offset,
        const std::string& via_interface_class = {},
        const std::string& forced_member = {});

    // Dispatches a bare `identifier = ...`/`identifier(...) = ...`/
    // `identifier.member = ...` statement to array-element assignment,
    // member assignment, or ordinary scalar assignment, in that order,
    // based on what immediately follows `identifier`.
    [[nodiscard]] bool parse_assignment_or_array_element(
        std::string identifier, const char type_character = '\0');

    // The number of dimensions `array` currently has, or (REQ-0219) will
    // have once its first `ReDim` allocates it. Once allocated,
    // `dimensions` (or its absence, for an ordinary 1-D array) is
    // authoritative; before that, a dynamic array's pre-declared
    // `dynamic_dimension_count` (from a comma-only `Dim`, e.g. `Dim
    // arr(,)`) takes precedence when set, so an index-count check against
    // an as-yet-unallocated multi-dimensional array reports the array's
    // real expected count instead of always assuming 1-D.
    [[nodiscard]] static std::size_t array_expected_dimension_count(
        const ArrayValue& array) noexcept;

    // The index count to check in a subscript: an unreached branch cannot
    // tell how many dimensions a not yet allocated array will get.
    [[nodiscard]] std::size_t subscript_dimension_count(
        const ArrayValue& array) const noexcept {
        if (!execute_ && !array.is_allocated && array.dimensions.empty() &&
            array.dynamic_dimension_count == 0U) {
            return static_cast<std::size_t>(-1);
        }
        return array_expected_dimension_count(array);
    }

    // Parses a comma-separated index-expression list "i1, i2, ..." (the
    // caller has already consumed the opening '('), coercing each to
    // `Long`, and leaves `offset_` just past the matching ')'. Always runs
    // regardless of `execute_` so the parser advances correctly even
    // during a dry-run pass; range-checking and flat-offset computation
    // are the caller's job (via `array_flat_offset`), skipped during a dry
    // run the same way every other runtime check in this evaluator is.
    // Shared by `parse_array_index` (read) and
    // `parse_array_element_assignment` (write). REQ-0210.
    static constexpr std::size_t kAnyDimensionCount =
        static_cast<std::size_t>(-1);

    [[nodiscard]] std::optional<std::vector<std::pair<Integer, std::size_t>>>
    parse_index_list(const std::size_t dimension_count);

    // Computes the flat storage offset for `indices` into `array` (already
    // count-matched by `parse_index_list`), range-checking each dimension
    // against its declared bounds. Only meaningful under real execution --
    // callers skip this during a dry run. REQ-0210.
    [[nodiscard]] std::optional<std::size_t> array_flat_offset(
        const ArrayValue& array,
        const std::vector<std::pair<Integer, std::size_t>>& indices);

    [[nodiscard]] bool parse_array_element_assignment(
        const std::string& identifier, const std::size_t identifier_offset);

    // Element assignment against an array held in `slot` (a variable or a
    // class-instance array field, REQ-0251); positioned at the '('.
    [[nodiscard]] bool parse_array_element_assignment_on(
        Value& slot, const std::size_t identifier_offset, bool as_new = false);

    [[nodiscard]] std::optional<Value> parse_expression();

    [[nodiscard]] std::optional<Value> parse_implication();

    [[nodiscard]] std::optional<Value> parse_equivalence();

    [[nodiscard]] std::optional<Value> parse_exclusive_or();

    [[nodiscard]] std::optional<Value> parse_or();

    [[nodiscard]] std::optional<Value> parse_and();

    [[nodiscard]] std::optional<Value> parse_not();

    // VB `Like`: ? any char, * any run, # digit, [list]/[!list] with ranges.
    template <class Text>
    [[nodiscard]] static bool like_match_units(const Text& text,
                                               const Text& pattern,
                                               const bool fold) {
        using Unit = typename Text::value_type;
        const auto lower = [](const Unit c) -> Unit {
            if constexpr (sizeof(Unit) == 1U) {
                return static_cast<Unit>(ascii_lower(static_cast<char>(c)));
            } else {
                return static_cast<Unit>(unit_to_lower(c));
            }
        };
        const auto same = [&](const Unit a, const Unit b) {
            return fold ? lower(a) == lower(b) : a == b;
        };
        std::function<bool(std::size_t, std::size_t)> match =
            [&](std::size_t t, std::size_t p) {
                while (p < pattern.size()) {
                    const Unit c = pattern[p];
                    if (c == Unit{'*'}) {
                        while (p < pattern.size() && pattern[p] == Unit{'*'}) {
                            ++p;
                        }
                        if (p == pattern.size()) {
                            return true;
                        }
                        for (std::size_t k = t; k <= text.size(); ++k) {
                            if (match(k, p)) {
                                return true;
                            }
                        }
                        return false;
                    }
                    if (c == Unit{'['} && p + 1 < pattern.size() &&
                        pattern[p + 1] == Unit{']'}) {
                        p += 2;  // `[]` is a zero-length string
                        continue;
                    }
                    if (t >= text.size()) {
                        return false;
                    }
                    if (c == Unit{'?'}) {
                        ++t;
                        ++p;
                    } else if (c == Unit{'#'}) {
                        if (!(text[t] >= Unit{'0'} && text[t] <= Unit{'9'})) {
                            return false;
                        }
                        ++t;
                        ++p;
                    } else if (c == Unit{'['}) {
                        const auto close = pattern.find(Unit{']'}, p + 2);
                        if (close == Text::npos) {
                            return false;
                        }
                        std::size_t q = p + 1;
                        bool negate = false;
                        // "[!]" is a list of the one character "!".
                        if (q + 1 < close && pattern[q] == Unit{'!'}) {
                            negate = true;
                            ++q;
                        }
                        bool hit = false;
                        while (q < close) {
                            if (q + 2 < close && pattern[q + 1] == Unit{'-'}) {
                                const Unit lo =
                                    fold ? lower(pattern[q]) : pattern[q];
                                const Unit hi = fold ? lower(pattern[q + 2])
                                                     : pattern[q + 2];
                                const Unit ch = fold ? lower(text[t]) : text[t];
                                if (ch >= lo && ch <= hi) {
                                    hit = true;
                                }
                                q += 3;
                            } else {
                                if (same(pattern[q], text[t])) {
                                    hit = true;
                                }
                                ++q;
                            }
                        }
                        if (hit == negate) {
                            return false;
                        }
                        ++t;
                        p = close + 1;
                    } else {
                        if (!same(c, text[t])) {
                            return false;
                        }
                        ++t;
                        ++p;
                    }
                }
                return t == text.size();
            };
        return match(0, 0);
    }

    [[nodiscard]] static bool like_pattern_valid(const std::string& pattern);
    [[nodiscard]] static bool like_match(const std::string& text,
                                         const std::string& pattern,
                                         const bool fold);

    [[nodiscard]] std::optional<Value> parse_comparison();

    [[nodiscard]] std::optional<Value> parse_concatenation();

    [[nodiscard]] std::optional<Value> parse_additive();

    [[nodiscard]] std::optional<Value> parse_star_slash();

    // REQ-0244: VB precedence is `* /` > `\` > `Mod` > `+ -`.
    [[nodiscard]] std::optional<Value> parse_integer_division();

    [[nodiscard]] std::optional<Value> parse_multiplicative();

    [[nodiscard]] std::optional<Value> parse_unary();

    // REQ-0244: `a ^ b` (left-associative, binds tighter than unary minus).
    [[nodiscard]] std::optional<Value> parse_power();

    // A class instantiation, either from `New ClassName` or (eagerly, a
    // documented simplification of VB6's lazy auto-instantiation semantics
    // for `Dim x As New ClassName`; see REQ-0203's Scope) from a `Dim`
    // declaration. Every declared field is initialized to its type's zero
    // value, matching a fixed-type variable's own default, before
    // `Class_Initialize` (if the class declares one) runs against the new,
    // fully field-initialized instance.
    // The size in bytes of a UDT as stored in a Binary/Random file (and
    // reported by `Len`): fixed strings are their length, a variable String
    // is its 2-byte descriptor plus text, scalars are their natural width.
    [[nodiscard]] std::size_t udt_byte_size(const Value& value) const;
    // The size and the alignment of a value inside a record in memory (what
    // LenB counts): fields are aligned to their own size, at most 4, and a
    // fixed-length string has two bytes for each character.
    [[nodiscard]] std::pair<std::size_t, std::size_t> udt_memory_layout(
        const Value& value, bool fixed_string, bool variant) const;
    // Copies a value inside a record to (`store`) or from its place `at` in the
    // bytes of the record in memory; bytes past the end stay as they are.
    // False for a value that has no bytes of its own there (a String of
    // variable length, a Variant, an object, a dynamic array).
    [[nodiscard]] bool transfer_udt_memory(Value& value, bool fixed_string,
                                           bool variant, std::string& bytes,
                                           std::size_t at, bool store) const;

    [[nodiscard]] std::optional<Value> instantiate_class(
        const std::string& class_name, const std::size_t offset);

    // Wraps parse_primary_base with postfix `.member`/`.member(args)`
    // handling, applied in a loop so a member that itself evaluates to an
    // object reference (a Variant-typed field or a Variant-returning
    // Function/Property Get holding one -- this evaluator's only routes to
    // an object-valued result besides a plain variable, since a dedicated
    // "As ClassName" method/property return type is deferred; see REQ-0203's
    // Scope) chains further (`a.b.c`), without every parse_primary_base exit
    // path needing to know about member access itself.
    [[nodiscard]] std::optional<Value> parse_primary();

    [[nodiscard]] std::optional<Value> parse_primary_base();

    // Reads `array_variable(index)`. `array_variable` is the array's
    // current Value (a reference into `variables_`, stable across this call
    // since expression parsing never inserts into that map).
    // The zero/default value for one of the fixed scalar type indices a
    // procedure parameter or Function return type can name (mirrors
    // `parse_type_keyword`'s non-Variant results).
    [[nodiscard]] static Value zero_value_for_index(
        const std::size_t type_index);

    // Parses one call argument. A bare identifier naming a declared
    // variable, with nothing else in its own argument slot, is captured as
    // a possible ByRef target; anything else (a literal, an operator
    // expression, `Not x`, `arr(i)`, an intrinsic/procedure call, ...)
    // parses as an ordinary expression with no write-back target.
    // With `defer_arrays`, a bare array variable is not copied: the
    // argument names it (lent_array) and invoke_definition lends it to a
    // ByRef array parameter or copies it then.
    [[nodiscard]] std::optional<CallArgument> parse_call_argument(
        bool defer_arrays = false);

    // Runs statements from the current offset_ until reaching `body_end`
    // (a procedure's own "End Sub"/"End Function" position, as recorded by
    // `scan_procedures`) or an Exit Sub/Exit Function. Mirrors `evaluate`'s
    // own top-level statement loop.
    [[nodiscard]] bool run_procedure_body(const std::size_t body_end);

    // Parses `(arg, arg, ...)` (already-consumed opening keyword/name), used
    // by both a module-level procedure call and a `.method(args)` call. A
    // missing `(` is treated as a parenthesis-free call with zero
    // arguments (REQ-0213) -- e.g. `Call NextId`, or the module-level/
    // sibling-method niladic-call fallback in `parse_primary_base` -- not
    // an error; the callee's own arity check rejects it with `WFC0072` if
    // it actually requires one or more arguments. A parenthesis-free call
    // *with* arguments (`Foo 5, 6`) remains unsupported, avoiding the
    // classic ambiguity between that form and other statement/expression
    // shapes; see REQ-0213's Scope.
    [[nodiscard]] std::optional<std::vector<CallArgument>>
    parse_call_argument_list();

    // Binds already-evaluated `arguments` to `definition`'s parameters into
    // a new local scope (widening/narrowing each ByVal-or-typed argument the
    // same way a `Dim`-typed assignment would, passing a Variant parameter
    // through unchanged, and accepting only an object reference for a
    // Property Set's `is_object_reference` parameter), runs the body against
    // `body_source` (the module's own source for a plain procedure, or a
    // class's own source for a method/property -- see scan_classes),
    // optionally within `instance_scope`'s field scope (see find_variable),
    // copies ByRef results back to their callers' variables, and returns the
    // call's result (the `binding_name` slot for a Function/Property Get,
    // `Empty` otherwise). Shared by call_procedure (module-level calls) and
    // parse_member_access_after_dot (method/property calls); the two differ
    // in how the callee is looked up and how its argument list is parsed
    // (parenthesized for a method call, a single already-evaluated
    // expression for a Property Let/Set), which is why they remain separate
    // callers rather than one further-generalized entry point.
    [[nodiscard]] std::optional<Value> invoke_definition(
        const ProcedureDef& definition, const std::string& binding_name,
        std::vector<CallArgument> arguments,
        const std::size_t identifier_offset, const std::string_view body_source,
        InstanceData* const instance);

    // Parses `(args)` for a call to the already-looked-up module-level
    // procedure `name`, then runs it via invoke_definition against the
    // module's own source and no instance scope.
    [[nodiscard]] std::optional<Value> call_procedure(
        const std::string& name, const std::size_t identifier_offset,
        const bool require_function);

    // Whether the list that follows belongs to what the function gives, not to
    // the function: `Made(1)` where Made has no parameters and gives a Variant
    // or an object is `Made()(1)`.
    [[nodiscard]] bool list_indexes_result(
        const ProcedureDef& definition) const;
    // The same for the Function or Property Get that `identifier` names, when
    // no Property Let (Set for `is_set`) takes the assignment `Made(1) = x`.
    [[nodiscard]] bool gives_indexed(const std::string& identifier,
                                     bool is_set);

    [[nodiscard]] std::optional<Value> parse_procedure_call(
        const std::string& name, const std::size_t identifier_offset);

    // Whether a method/property call is currently executing, and if so, its
    // instance and class (see instance_scopes_). Used to resolve an
    // unqualified call/read to a sibling member of the class currently
    // executing -- the implicit-Me equivalent VB6 itself provides for a
    // class's own members, without spelling out `Me.`.
    [[nodiscard]] InstanceData* current_instance() noexcept;
    [[nodiscard]] const ClassDef* current_class_def();

    // Whether the class running has a method or a property `name` of its own,
    // declared in it or built in (`Caption` of a form).
    // Unqualified, that name is the class's own member there, whatever a
    // standard module calls so (a procedure or a variable).
    [[nodiscard]] bool names_own_member(const std::string& name);
    // Whether the code running is a form's (or a UserControl's) and its class
    // has the built-in member `name`. The members of the extender (`Left` of a
    // UserControl) are not of the class.
    [[nodiscard]] bool names_built_in_member(const std::string& name);
    // Whether `name` is the one just read as `Module.name`: then neither a
    // variable of the procedure nor a member of the class is meant.
    [[nodiscard]] bool means_module(const std::string& name) const;
    // The constants of the class whose code runs or is scanned, if any.
    [[nodiscard]] Scope* own_class_constants();
    // The method `name` of the class running, or nullptr.
    [[nodiscard]] const ProcedureDef* own_method(const std::string& name);
    // The procedure of a standard module that `name` means here, or nullptr
    // when there is none or the class running has a member of that name.
    [[nodiscard]] const ProcedureDef* module_procedure(const std::string& name);
    // Whether `Name$` can mean the class's own function `definition`: `Left$`
    // in a class with a numeric Left is still the string function.
    [[nodiscard]] bool fits_type_character(const ProcedureDef& definition,
                                           const char type_character) const;
    // Whether `name` can be called as a statement: a method of the class
    // running or a procedure of a standard module.
    [[nodiscard]] bool names_callable(const std::string& name);
    // Calls what names_callable() found.
    [[nodiscard]] std::optional<Value> call_unqualified(
        const std::string& name, const std::size_t identifier_offset,
        const bool require_function);

    // REQ-0206: whether a `Private` field/method/property of `class_def`
    // may be accessed via `.`/`Call ...`/`Set ...` right now. Private
    // visibility in VB6 is per-*class*, not per-instance: code executing
    // inside any method of the *same* class may reach a Private member of
    // *any* instance of that class (including, but not only, `Me`), while
    // code executing at module level or inside a *different* class's
    // method may not. `is_private` members of `class_def` are otherwise
    // fully accessible (this check is a no-op for a Public member).
    // REQ-0233: `bypass_for_interface_dispatch` lets a call reached
    // through an interface-typed reference (`parse_member_access_after_
    // dot`'s own `via_interface_class`) reach a `Private`-declared
    // interface-implementation member -- real VB6 practice, since a
    // `Private Sub IShape_Draw()` is deliberately hidden from *direct*
    // access while still being the whole point of implementing the
    // interface in the first place. Every other caller leaves this
    // `false`, preserving the existing per-class visibility rule
    // unchanged.
    [[nodiscard]] bool member_accessible(
        const ClassDef& class_def, const bool is_private,
        const bool bypass_for_interface_dispatch = false);

    // Whether the class has the member, or the record the field; `name` in
    // lower case.
    [[nodiscard]] bool has_member(const InstanceData& instance,
                                  const ClassDef& class_def,
                                  const std::string& name,
                                  const std::string& via_interface_class) const;

    // The `Me` keyword: a fresh ObjectInstance sharing the current class
    // member's own instance (see current_instance), via
    // enable_shared_from_this so it shares that instance's existing control
    // block rather than creating a second, independent one. `offset` is the
    // `Me` token's own position, for the "only valid inside a class member"
    // diagnostic.
    [[nodiscard]] std::optional<Value> me_value(const std::size_t offset);

    // If `value` currently holds the *only* remaining reference to a live
    // instance (`use_count() == 1`), invokes its class's `Class_Terminate`
    // now, if declared, before `value` is itself overwritten or destroyed by
    // the caller, then cascades the same check into the instance's own
    // fields (REQ-0234): a field that was itself only reachable through this
    // now-dying instance must have its own `Class_Terminate` run too, the
    // same way a real VB6 instance's fields are released, and possibly
    // cascade further, once the instance holding them is freed. Cascading
    // happens whether or not this instance itself declares `Class_Terminate`
    // -- an instance's fields go out of scope along with it regardless.
    // Returns false only when an invoked Class_Terminate body (this
    // instance's own, or a cascaded field's) itself raised an error
    // (propagated as this statement's own failure).
    //
    // Deliberately called only from well-defined, non-reentrant-hazardous
    // points -- Set's overwrite, a Variant's plain-`=` overwrite, and (via
    // drain_scope_instances) a call frame's locals at the end of a call, the
    // module scope at the end of the program, and (recursively, here) a
    // terminating instance's own fields -- never from a C++ destructor.
    // Hooking ~InstanceData itself was considered and rejected: an
    // instance's last shared_ptr reference can be dropped from *inside*
    // another container's own teardown (a Scope's `variables` map
    // destroying its Values as part of `scopes_.pop_back()`, or the
    // Interpreter's own member destruction at the very end of the program),
    // and reentrantly calling back into this evaluator's mutable state
    // (`scopes_.push_back` for the call frame, mid-`pop_back` of that same
    // deque) from within that teardown is undefined behavior. Calling from
    // these explicit points instead means Class_Terminate always runs while
    // the interpreter is fully alive and not mid-teardown of anything; the
    // field cascade below runs from this same well-defined point, while the
    // dying instance's own shared_ptr is still alive and its `fields` Scope
    // still populated, rather than waiting for ~InstanceData to reach them.
    [[nodiscard]] bool terminate_if_last_reference(Value& value);
    // A running statement can hold the last reference to an instance: the
    // object of a call, a ByVal argument, the result of a call or the object
    // of a With block. The points above see another reference then and leave
    // the instance alone, so the statement notes such objects here and
    // checks them when it ends (and before a nested statement starts).
    // Nothing is noted outside a statement: the caller holds its objects.
    void hold_object(const Value& value);
    // Terminates the noted objects from `mark` on that nothing else refers
    // to, and forgets the others: whoever holds those terminates them.
    [[nodiscard]] bool release_held_objects(const std::size_t mark);
    // The same for the statements of the running procedure, unless the
    // statement is skipped or is leaving a block or the procedure.
    [[nodiscard]] bool settle_held_objects();
    // Form_Terminate of an unloaded form whose last reference goes (VB6
    // raises it then, not at Unload); true for any other instance.
    [[nodiscard]] bool terminate_released_form(InstanceData& instance);

    // Drains every ObjectInstance-holding variable in `scope` (a call
    // frame's locals at the end of a call, or the module scope at the end
    // of the program), terminating each one that has become the last
    // reference (see terminate_if_last_reference) and then clearing it to
    // Empty. Clearing as it goes, one variable at a time, rather than
    // checking every variable first and clearing afterward, matters for two
    // reasons: it gives two same-frame variables that alias the same
    // instance an accurate use_count when each is checked in turn (whichever
    // is drained second correctly sees the first's reference already
    // gone), and it means the scope's own destructor (whether that runs via
    // an explicit `scopes_.pop_back()` right after this returns, or the
    // Interpreter's own final teardown for the module scope) never touches
    // a live ObjectInstance, avoiding the reentrancy hazard
    // terminate_if_last_reference's own comment describes. A caller-visible
    // return value (the function's result, or a ByRef argument's write-back
    // target) must already have been copied out before calling this, since
    // a copy bumps use_count and correctly prevents that instance from
    // being treated as terminable here.
    [[nodiscard]] bool drain_scope_instances(Scope& scope);

    // Parses `(args)` for a call to `class_def`'s already-looked-up
    // `member_name` method on `instance`, requiring it to be a Function
    // when `require_function` (an expression-context call; false for a
    // `Call`-statement Sub invocation). Shared by parse_member_access_after_dot
    // (an explicit `obj.Method(args)`) and parse_primary_base/
    // parse_call_statement (an unqualified sibling call resolved via
    // current_instance/current_class_def).
    [[nodiscard]] std::optional<Value> call_class_method(
        InstanceData& instance, const ClassDef& class_def,
        const std::string& member_name, const std::size_t member_offset,
        const bool require_function,
        const bool bypass_for_interface_dispatch = false);

    // Parses `.member` or `.member(args)` immediately after `base`'s own
    // '.' has already been consumed (see parse_primary's postfix loop).
    // `base` must currently be an object reference (Nothing or a live
    // instance); `base_offset` is used for the "requires an object
    // reference"/"Invalid use of Nothing" diagnostics. Dispatches to a
    // method call (a `(` follows the member name), a Property Get, or a
    // plain field read, in that order -- a class cannot declare a field and
    // a Property accessor under the same name (see scan_class_body), so
    // this order is unambiguous.
    // `held(args)` where `held` is an object: calls its default member
    // (a method or property Get) with the parenthesized arguments.
    // Native stand-ins for common Win32 routines reached through `Declare`
    // (INI files, user and path queries); nullopt when `name` is unknown.
    // LoadResString(id) / LoadResData(id, type) over the project's .res file.
    [[nodiscard]] std::optional<Value> load_resource_builtin(
        const std::string_view name, const std::vector<Value>& arguments,
        std::size_t offset);
    // Reads `Lib`, `Alias` and the parameter list of a `Declare` line that
    // starts at `from` (dllcall.cpp).
    void scan_declare_signature(ProcedureDef& external,
                                const std::string& declared_name,
                                std::size_t from);
    // `AddressOf name`: the address a DLL routine calls to run the procedure
    // (callbacks.cpp); run_callback runs it with the routine's arguments.
    [[nodiscard]] std::optional<Value> address_of(const std::string& name,
                                                  std::size_t offset);
    void forget_callbacks() noexcept;
    // Calls the declared routine in its DLL; empty when it cannot
    // (dllcall.cpp).
    [[nodiscard]] std::optional<Value> call_declared_dll(
        const ProcedureDef& definition, std::vector<CallArgument>& arguments,
        std::size_t offset);
    [[nodiscard]] std::optional<Value> emulate_win32_call(
        std::string name, std::vector<CallArgument>& arguments,
        std::size_t offset);
    // Late-bound COM Automation client (REQ-0286); com_automation.cpp.
    [[nodiscard]] std::optional<Value> com_create_object(
        const std::string& progid, std::size_t offset);
    [[nodiscard]] std::optional<Value> com_get_object(const std::string& path,
                                                      const std::string& progid,
                                                      std::size_t offset);
    // `obj.member[(args)]` as an expression: the `.` and name are consumed.
    [[nodiscard]] std::optional<Value> com_get_member(
        InstanceData& instance, const std::string& name,
        std::size_t member_offset);
    // `obj.member ...` as a statement: a property assignment, a method call
    // (with or without parentheses), or the start of a longer chain.
    [[nodiscard]] bool com_member_statement(
        const Value& base, const std::string& name, std::size_t member_offset,
        const std::optional<std::string>& bang_key = std::nullopt);
    // `Set obj.member = expr`.
    [[nodiscard]] bool com_set_member(const Value& base,
                                      const std::string& name,
                                      std::size_t member_offset);
    // `obj(args)` / the default member.
    // `obj!key`: consumes the `!` and key when one follows, else nullopt.
    [[nodiscard]] std::optional<std::string> take_bang_key();
    // The default member of `holder` called with already-evaluated arguments.
    [[nodiscard]] std::optional<Value> call_default_member_with(
        const ObjectInstance& holder, std::vector<CallArgument> arguments,
        std::size_t member_offset);
    [[nodiscard]] std::optional<Value> com_get_member_with(
        InstanceData& instance, const std::string& name,
        std::vector<CallArgument>& arguments, std::size_t offset);
    // Assigns a property of a COM object from an evaluated value.
    [[nodiscard]] bool com_put_member(InstanceData& instance,
                                      const std::string& name,
                                      std::vector<CallArgument>& arguments,
                                      const Value& value, std::size_t offset);
    // `CallByName` on a COM object: `kind` is the call type.
    [[nodiscard]] std::optional<Value> com_call_by_name(
        InstanceData& instance, const std::string& member, int kind,
        std::vector<CallArgument>& arguments, std::size_t offset);
    // "{CLSID}" of a ProgID (or of text already in that form), else empty.
    [[nodiscard]] std::string com_progid_to_clsid(const std::string& progid);
    // Wraps an IUnknown (a control a site created) as an object value and
    // releases the caller's reference.
    [[nodiscard]] Value com_wrap_unknown(void* unknown);
    // Replaces a COM object by its default property value when it has one
    // (repeating while the result is itself a COM object).
    void com_default_value(Value& value);
    [[nodiscard]] bool com_let_value(Value& value, const std::size_t offset);
    [[nodiscard]] std::optional<Value> com_default_member(
        InstanceData& instance, std::size_t member_offset);
    // The elements `For Each` visits.
    [[nodiscard]] std::optional<ArrayValue> com_enumerate(
        InstanceData& instance, std::size_t offset);
    [[nodiscard]] std::string com_type_name(InstanceData& instance);
    // Forms and intrinsic controls (REQ-0289); forms.cpp.
    friend struct FormSupport;
    friend struct ControlSiteSupport;
    friend struct NativeSupport;
    // The text of a compiled program, so the built-in classes it mentions are
    // registered for the engine.
    std::string native_scan_text_;
    friend struct ComServerSupport;
    // Whether `member` of `instance` is served by its native object rather
    // than by VB members of the instance's class.
    [[nodiscard]] bool native_owns(InstanceData& instance,
                                   const std::string& member);
    [[nodiscard]] std::optional<Value> native_get_member(
        InstanceData& instance, const std::string& name,
        std::size_t member_offset);
    [[nodiscard]] std::optional<Value> native_get_member_with(
        InstanceData& instance, const std::string& name,
        std::vector<CallArgument>& arguments, std::size_t member_offset);
    [[nodiscard]] bool native_member_statement(const Value& base,
                                               const std::string& name,
                                               std::size_t member_offset);
    [[nodiscard]] bool native_set_member(const Value& base,
                                         const std::string& name,
                                         std::size_t member_offset);
    // The native object a form's unqualified name refers to (implicit Me).
    [[nodiscard]] std::optional<Value> native_implicit_member(
        const std::string& name);
    // Creates the form's window, controls and native object (after fields).
    [[nodiscard]] bool create_form_instance(
        const std::shared_ptr<InstanceData>& instance, const ClassDef& def,
        std::size_t offset);
    // Statements `Load Form`, `Unload Form`, and the startup/message loop.
    [[nodiscard]] bool parse_load_unload_statement(bool unload);
    [[nodiscard]] bool run_forms_at_exit();
    // Dispatches the queued form events (DoEvents).
    [[nodiscard]] bool pump_forms();
    // Forgets the error an optional operation raised.
    void clear_error_for_retry() { error_ = wfc::Evaluation{}; }
    // The pending diagnostic plus the Err object, for speculative parses that
    // may fail and then fall back (a failed attempt must not leave Err set).
    struct ErrorSnapshot {
        wfc::Evaluation error;
        const char* source_data;
        Integer number;
        Integer erl;
        std::string description;
        std::string source;
        std::string help_file;
        Integer help_context;
    };
    [[nodiscard]] ErrorSnapshot snapshot_error() const {
        return {error_,         error_source_data_, err_number_,
                err_erl_,       err_description_,   err_source_,
                err_help_file_, err_help_context_};
    }
    void restore_error(ErrorSnapshot snapshot) {
        error_ = std::move(snapshot.error);
        error_source_data_ = snapshot.source_data;
        err_number_ = snapshot.number;
        err_erl_ = snapshot.erl;
        err_description_ = std::move(snapshot.description);
        err_source_ = std::move(snapshot.source);
        err_help_file_ = std::move(snapshot.help_file);
        err_help_context_ = snapshot.help_context;
    }
    [[nodiscard]] bool has_pending_error() const {
        return !error_.diagnostic.empty();
    }
    // What begin_debug_access changes and end_debug_access puts back.
    struct DebugAccess {
        ErrorSnapshot error;
        std::string_view source;
        std::size_t offset;
        bool execute;
        bool variant_operand;
        bool variant_string;
        bool variant_number;
        std::size_t scope;
        std::size_t scope_size;
        std::vector<InstanceData*> instances;
        const ProcedureDef* procedure;
        DebugHook* hook;
    };
    [[nodiscard]] DebugAccess begin_debug_access(const DebugFrame* frame,
                                                 std::string_view text);
    void end_debug_access(DebugAccess saved);
    // `SendKeys keys [, wait]` (REQ-0289).
    [[nodiscard]] bool parse_sendkeys_statement(std::size_t offset);
    // MsgBox / InputBox on the Win32 host; nullopt when not running GUI.
    [[nodiscard]] std::optional<long> ui_message_box(const std::string& text,
                                                     const std::string& title,
                                                     long style);
    // `handled` is false when no dialog was shown.
    [[nodiscard]] std::optional<std::string> ui_input_box(
        const std::string& prompt, const std::string& title,
        const std::string& initial, bool& handled);
    // LoadPicture and SavePicture (REQ-0291); pictures.cpp.
    [[nodiscard]] std::optional<Value> load_picture_builtin(
        const std::vector<Value>& arguments, std::size_t offset);
    [[nodiscard]] bool parse_savepicture_statement(std::size_t offset);
    [[nodiscard]] bool native_type_matches(
        const std::string& declared_class_name,
        const InstanceData& source) const;
    // Registers `As TextBox`, `As Control`, ... for the names a program uses.
    void register_native_types();
    // `Screen.ActiveForm` (0) and `Screen.ActiveControl` (1).
    [[nodiscard]] Value form_active(int what);
    // A screen metric as full-screen mode scales it; false when it does not.
    [[nodiscard]] bool form_screen_metric(long index, long& value);
    // `Screen.MousePointer`: shown over every form while it is not 0.
    void form_screen_pointer(long pointer);
    // `WfcDialog(kind, title, dir, file, filter, ext, index, flags, color
    // [, font, size, bold, italic])`: runs a native dialog; see
    // builtin_class_sources.hpp.
    [[nodiscard]] std::optional<Value> form_dialog(
        const std::vector<Value>& arguments, std::size_t offset);
    // Drawing on forms and picture boxes (REQ-0290).
    [[nodiscard]] InstanceData* implicit_form_surface();
    [[nodiscard]] bool form_print(InstanceData& surface,
                                  const std::string& text, bool newline);
    [[nodiscard]] bool parse_graphics_point(double& x, double& y);
    [[nodiscard]] bool parse_surface_statement(InstanceData& surface,
                                               const std::string& keyword,
                                               std::size_t offset);
    // The surface the Print statement being parsed draws on, or null for the
    // console.
    InstanceData* print_surface_{nullptr};
    // The next scripted answer for a `msgbox` or `inputbox` dialog.
    [[nodiscard]] std::optional<std::string> form_dialog_answer(
        const std::string& kind);
    std::shared_ptr<FormRuntime> forms_;
    std::string startup_form_;
    // COM server mode (com_automation.cpp).
    std::string serve_mode_;
    std::string typelib_path_;
    std::string project_name_;
    long serve_timeout_ms_{600000};
    std::vector<wfc::ServedClass> served_;
    std::vector<unsigned long> served_cookies_;
    [[nodiscard]] bool com_serve();
    void com_serve_loop();
    void com_unserve();
    // "{CLSID}" of a served ProgID, or empty.
    [[nodiscard]] std::string served_clsid(const std::string& progid) const;
    std::string ui_script_;
    long exit_after_ms_{0};
    std::string ui_mode_;
    bool fit_screen_{false};
    double fit_width_{0.0};
    double fit_height_{0.0};
    std::string fit_screen_size_;
    std::string screenshot_directory_;
    // Subscribes to a COM object's default outgoing interface.
    bool com_connect_events(InstanceData& instance);
    // Dispatches queued window messages (COM events, async servers).
    void com_pump_messages();
    // Runs every WithEvents handler of `source` for `event_name`.
    [[nodiscard]] bool dispatch_event_to_sinks(
        InstanceData& source, const std::string& event_name,
        const std::vector<CallArgument>& arguments, std::size_t offset);
    // A handler for a COM event failed; the failing call reports it.
    bool com_event_failed_{};
    [[nodiscard]] std::optional<Value> call_default_member(
        const ObjectInstance& holder, std::size_t member_offset);
    [[nodiscard]] std::optional<Value> parse_member_access_after_dot(
        const Value base, const std::size_t base_offset,
        const bool require_function = true,
        const std::string& via_interface_class = {});

    // `Call name(args)` -- the only supported way to invoke a Sub as a
    // statement, or a Function while discarding its result, matching real
    // VB6's `Call` statement (this evaluator does not support VB6's other,
    // parenthesis-free `name arg1, arg2` statement-call form; see
    // REQ-0202's Scope).
    [[nodiscard]] bool parse_call_statement();

    // Skips over a module-level `Sub`/`Function` declaration during the
    // main top-to-bottom pass: its body only runs when called, not where
    // it's textually written. `scan_procedures` already registered it
    // (including its `declaration_end`) before this pass began.
    // `Property Get|Let|Set Name(...) ... End Property` in a standard module:
    // `Property` has been consumed; skips the whole declaration.
    [[nodiscard]] bool parse_property_declaration_skip(
        const std::size_t statement_offset);

    [[nodiscard]] bool parse_procedure_declaration_skip(
        const std::size_t statement_offset);

    [[nodiscard]] std::optional<Value> parse_array_index(Value& array_variable,
                                                         bool as_new = false);

    [[nodiscard]] static bool is_misc_function_name(
        const std::string_view name);

    // REQ-0246: financial functions, FormatNumber/Currency/Percent, Partition.
    [[nodiscard]] std::optional<Value> evaluate_misc_function(
        const std::string_view name, std::vector<Value>& arguments,
        const std::size_t offset);

    // The parameters of the interface member that the method `member`
    // ("ishape_area") of the object's class implements, or null.
    [[nodiscard]] const std::vector<ProcedureParameter>* interface_parameters(
        const std::string& member, std::size_t count,
        const InstanceData* instance) const;

    // CallByName(object, name, call type, arguments...) -- REQ-0263. The
    // arguments go to the member as the call has them, by reference too.
    [[nodiscard]] std::optional<Value> call_by_name(
        std::vector<CallArgument>& arguments, std::size_t offset);

    // A member found by name at run time (member_call.cpp): `flags` is the
    // call type, `assigned` the value of a Let or Set and an empty `member`
    // the default one. The errors are those of Visual Basic.
    [[nodiscard]] std::optional<Value> late_member(
        const Value& object, std::string member, int flags,
        std::vector<CallArgument> arguments, const Value* assigned,
        std::size_t offset);
    // The call type that assigns `value` to a member from outside the
    // program, where a host does not say Let or Set.
    [[nodiscard]] int late_put_kind(const InstanceData& instance,
                                    const std::string& member,
                                    const Value& value) const;
    // The same for what a property, function or variable gave;
    // `empty_field`: an Object variable that is assigned without Set.
    [[nodiscard]] std::optional<Value> late_default_member(
        const Value& holder, int flags, std::vector<CallArgument> arguments,
        const Value* assigned, bool empty_field, std::size_t offset);
    [[nodiscard]] std::optional<Value> late_field(InstanceData& instance,
                                                  const std::string& member,
                                                  const MemberShape& shape,
                                                  int flags,
                                                  const Value* assigned,
                                                  std::size_t offset);
    [[nodiscard]] std::optional<Value> late_element(
        const ArrayValue& array, const std::vector<CallArgument>& arguments,
        std::size_t offset);
    // The value of a Let for a class of Visual Basic: an object gives its
    // default value, and one without is a type mismatch for a typed value.
    [[nodiscard]] bool late_value_fits(Value& value, bool to_variant,
                                       std::size_t offset);
    [[nodiscard]] MemberShape shape_of_member(const InstanceData& instance,
                                              const ClassDef& class_def,
                                              const std::string& member,
                                              bool own_class) const;
    // `object.Name(...)` in the text: whether it is a call that only the
    // object itself can check, and what it has under the name.
    [[nodiscard]] bool is_late_member(const InstanceData& instance,
                                      const ClassDef& class_def,
                                      const std::string& member,
                                      const std::string& declared_class,
                                      MemberShape& shape);
    // Whether `= value` follows, behind an argument list or not.
    [[nodiscard]] bool assignment_follows() const;
    // The rest of `object.Name(...) = value`, with or without Set.
    [[nodiscard]] bool parse_late_assignment(const Value& object,
                                             const std::string& member,
                                             int flags, std::size_t offset);

    [[nodiscard]] static bool is_date_function_name(
        const std::string_view name);

    [[nodiscard]] static double current_date_serial();

    // REQ-0242: Date/Time intrinsics.
    [[nodiscard]] std::optional<Value> evaluate_date_function(
        const std::string_view name, std::vector<Value>& arguments,
        const std::size_t offset);

    [[nodiscard]] std::optional<Value> parse_function_call(
        const std::string_view identifier, const std::size_t identifier_offset);

    [[nodiscard]] std::optional<Value> parse_function_call_impl(
        const std::string_view identifier, const std::size_t identifier_offset);

    // Rules of the library measured under Visual Basic 6 (library_rules.cpp):
    // true when `result` is the answer; `variant` tells which arguments are
    // Variants of the program.
    // Which arguments of the library call being evaluated are written as a
    // plain variable name (`Str(flag)`, not `Str(Not flag)`).
    std::vector<bool> library_argument_is_variable_;
    // ...and which of them name a fixed-length String variable.
    std::vector<bool> library_argument_is_fixed_string_;
    [[nodiscard]] bool measured_library_call(std::string_view identifier,
                                             std::vector<Value>& arguments,
                                             const std::vector<bool>& variant,
                                             std::size_t offset,
                                             std::optional<Value>& result);

    [[nodiscard]] std::optional<Value> parse_string();

    // Consume `digits[.digits][(e|E)[+|-]digits]` from the current position,
    // returning true when a fractional or exponent part made it a Double form.
    [[nodiscard]] bool lex_number_span() noexcept;

    [[nodiscard]] std::optional<Value> parse_double(const std::size_t start,
                                                    const std::size_t end);

    [[nodiscard]] std::optional<Value> parse_single(const std::size_t start,
                                                    const std::size_t end);

    [[nodiscard]] std::optional<Value> parse_short_integer(
        const std::size_t start, const std::size_t end);

    // Parse a non-negative decimal span into a Currency scaled int64,
    // without an intermediate floating-point conversion, so a value with
    // more significant digits than a double can represent exactly (up to
    // Currency's full 19-digit magnitude) still parses exactly. Currency
    // literals do not support exponent notation.
    [[nodiscard]] std::optional<Value> parse_currency(const std::size_t start,
                                                      const std::size_t end);

    [[nodiscard]] std::optional<Value> parse_number();

    [[nodiscard]] std::optional<Value> parse_negative_number();

    // Round a Double to the nearest Long using banker's rounding (the default
    // IEEE round-to-nearest-even, matching VB6), rejecting out-of-range values.
    [[nodiscard]] std::optional<Value> round_double_to_long(
        const double number, const Integer minimum, const Integer maximum,
        const std::size_t offset);

    // Round a Double to the nearest Int16 (VB6 Integer) using banker's
    // rounding, rejecting out-of-range values.
    [[nodiscard]] std::optional<Value> round_double_to_short_integer(
        const double number, const std::size_t offset);

    // Render a Currency's exact scaled value as decimal digits: the whole
    // part, then a '.' and up to four fraction digits with trailing zeros
    // trimmed (an exact whole amount has no decimal point at all), matching
    // the shortest-round-tripping-form convention this evaluator already
    // uses for Double/Single rendering. No leading space (see render_str_
    // style callers, which add one for Str's sign-space convention).
    [[nodiscard]] static std::string render_currency(const std::int64_t scaled);

    // Advance the verified VB6-reference Rnd generator by one 24-bit linear
    // congruential step: state' = (state * 0x43FD43FD + 0xC39EC3) mod 2^24.
    // Confirmed byte-for-byte against a local VB6 6.00.8176 probe.
    [[nodiscard]] static std::uint32_t rnd_step(
        const std::uint32_t state) noexcept;

    [[nodiscard]] static double rnd_value(const std::uint32_t state) noexcept;

    // WFC-owned deterministic seed hash used by Randomize(number) and
    // Rnd(negative). The reference VB6 runtime's own per-seed sequence is not
    // reproducible even for an explicit Randomize argument (confirmed by a
    // local probe: repeated Randomize calls with the same argument produced
    // different subsequent Rnd() results), so no formula could truthfully
    // claim to match it. This hash instead guarantees a WFC-specific
    // contract: the same seed always produces the same subsequent sequence.
    [[nodiscard]] static std::uint32_t seed_from_number(
        const double value) noexcept;
    [[nodiscard]] static std::uint32_t reseed_from_high_word(
        std::uint32_t state, std::uint32_t high_word) noexcept;
    [[nodiscard]] static std::uint32_t reseed_from_number(
        std::uint32_t state, double value) noexcept;

    // Non-deterministic seed source for argument-less Randomize, matching
    // VB6's documented system-timer-based reseeding.
    [[nodiscard]] static double entropy_seed();
    [[nodiscard]] static std::optional<double> fixed_random_seed();

    [[nodiscard]] const Integer* require_integer(
        const Value& value, const std::size_t operator_offset);

    [[nodiscard]] const bool* require_boolean(
        const Value& value, const std::size_t operator_offset);

    // A ternary logical operand: Null and Empty are valid inputs everywhere
    // a Boolean is otherwise required for And/Or/Not/Xor/Eqv/Imp. Null
    // coerces to the ternary "unknown" state (nullopt); Empty coerces to
    // False, matching the verified CBool(Empty) = False behavior. Returns
    // nullopt with an error already set only for a genuinely wrong type.
    struct TernaryOperand {
        bool is_null{};
        bool value{};
    };

    [[nodiscard]] std::optional<TernaryOperand> coerce_ternary_operand(
        const Value& value, const std::size_t operator_offset);

    // Coerce an If/While/Do condition value to a Boolean, treating Null and
    // Empty as False (verified: `If Null Then` takes the Else branch with
    // no runtime error, unlike CBool(Null), which does error). Returns
    // nullopt with an error already set only for a genuinely wrong type.
    [[nodiscard]] std::optional<bool> coerce_condition_boolean(
        const Value& value, const std::size_t offset,
        const std::string_view error_code,
        const std::string_view error_message);

    // Converts a non-integer numeric or numeric-String operand of a bitwise
    // operator to Long (rounded); returns false on overflow.
    [[nodiscard]] bool widen_bitwise_operand(Value& value, std::size_t offset);
    [[nodiscard]] std::optional<Value> logical_binary(
        const Value& left, const Value& right, const char operation,
        const std::size_t operator_offset);

    // Whether strings compare as `Option Compare Text` says for the code
    // that is running (its module's option, or the program's).
    [[nodiscard]] bool text_compare_here() const;

    [[nodiscard]] int compare_strings(const std::string_view left_in,
                                      const std::string_view right_in) const;

    [[nodiscard]] bool values_equal(const Value& left,
                                    const Value& right) const;

    [[nodiscard]] std::optional<Value> compare(
        const Value& left, const Value& right, const std::string_view operation,
        const std::size_t operator_offset);

    // How Select Case orders its selector against a Case value
    // (select_case.cpp): -1, 0 or 1, or nullopt with `error` 0 when a Null
    // makes them unordered (no Case matches) and `error` set to the number of
    // the Visual Basic error when a conversion fails. `*_variant` say an
    // operand is a Variant.
    // How the operators = <> < <= > >= order two operands (select_case.cpp):
    // like select_case_order, but nullopt with `error` 0 is a Null result.
    [[nodiscard]] std::optional<int> operator_order(const Value& left,
                                                    bool left_variant,
                                                    const Value& right,
                                                    bool right_variant,
                                                    int& error);
    // `left op right` as Visual Basic compares: a Boolean or Null Value.
    [[nodiscard]] std::optional<Value> compare_operands(
        const Value& left, bool left_variant, const Value& right,
        bool right_variant, std::string_view operation,
        std::size_t operator_offset);
    [[nodiscard]] std::optional<int> select_case_order(const Value& selector,
                                                       bool selector_variant,
                                                       const Value& value,
                                                       bool value_variant,
                                                       int& error);

    // `left op right` for the arithmetic and logical operators, as Visual
    // Basic 6 evaluates them (arithmetic.cpp): `+ - * /` as themselves,
    // `\` and `%` (Mod), `^`, and `A`nd, `O`r, `X`or, `E`qv, `I`mp. The
    // `*_variant` flags say an operand is a Variant. An error of Visual Basic
    // is raised as a run-time error.
    [[nodiscard]] std::optional<Value> arithmetic(
        const Value& left, bool left_variant, const Value& right,
        bool right_variant, char operation, std::size_t operator_offset);
    // Unary minus (`negate`) or `Not` of one operand.
    [[nodiscard]] std::optional<Value> unary_operation(const Value& value,
                                                       bool variant,
                                                       bool negate,
                                                       std::size_t offset);

    // Evaluate `+`, `-`, `*`, and `/`. Two Long operands under `+`/`-`/`*` keep
    // the exact integer path (including overflow); every other combination
    // computes in the wider of the two operand categories, in VB6's
    // Long < Currency < Single < Double promotion order (a Long-only `/`
    // still promotes to Double, matching the pre-existing rule). Currency
    // computes with exact scaled-int64 arithmetic rather than floating
    // point, preserving its whole point: exact decimal money math.
    // REQ-0247: Byte participates in arithmetic as a Long.
    [[nodiscard]] static Value widen_byte(const Value& value);

    [[nodiscard]] std::optional<Value> numeric_binary(
        const Value& left_in, const Value& right_in, const char operation,
        const std::size_t operator_offset);

    // Coerce a numeric operand to Long for the integer operators, rounding a
    // Double to the nearest even integer (VB6 banker's rounding). Non-numeric
    // operands and out-of-range magnitudes are rejected.
    [[nodiscard]] std::optional<Integer> coerce_long(
        const Value& value, const std::size_t operator_offset);

    [[nodiscard]] std::optional<Value> integer_binary(
        const Value& left_in, const Value& right_in, const char operation,
        const std::size_t operator_offset);

    // Exact, checked Int16 (VB6 Integer) `+`/`-`/`*` for two Int16 operands.
    // Callers guarantee both operands are already Int16 and the operation is
    // not `/` (which always promotes to Double, matching Long op Long).
    [[nodiscard]] std::optional<Value> short_integer_binary(
        const Value& left, const Value& right, const char operation,
        const std::size_t operator_offset);

    // REQ-0268: VB6 renders a Double with 15 significant digits and a Single
    // with 7 (C's %G rules: exponent form below 1E-4 or from 1E15/1E7 up).
    [[nodiscard]] static std::string render_floating(const double number,
                                                     const int digits);

    [[nodiscard]] static std::string render(const Value& value);

    void set_error(const std::string_view code, const std::string_view message,
                   const std::size_t offset);

    const char* error_source_data_{};
    std::string_view source_;
    // The standard-module program text: where module procedures live, even
    // while a class member (whose own text is `source_`) is executing.
    std::string_view main_source_;
    bool allow_identifiers_;
    const char* main_source_data_{};
    std::size_t offset_{};
    // scopes_[0] is the single module-level scope; every entry after it is
    // one active procedure call's local scope (its parameters and locally
    // Dim'd variables), pushed on call and popped on return. Variable
    // lookups only ever consult scopes_.back() and scopes_.front() -- never
    // any frame in between -- matching VB6's module/procedure two-level
    // scoping.
    // A std::deque, not std::vector: pushing/popping a call frame must
    // never invalidate a Value* captured earlier (e.g. a ByRef argument's
    // write-back target from an enclosing call) -- std::deque guarantees
    // references and pointers to existing elements survive push_back/
    // pop_back, where std::vector's reallocation would not.
    std::deque<Scope> scopes_{Scope{}};
    std::unordered_map<std::string, ProcedureDef> procedures_;
    // Class module sources supplied alongside the standard module (see
    // wfc::ClassModuleSource), and the class definitions scan_classes()
    // extracts from them (keyed by lowercased class name, like every other
    // identifier lookup in this evaluator).
    std::vector<wfc::ClassModuleSource> class_sources_;
    std::unordered_map<std::string, ClassDef> class_definitions_;
    // The stack of instances currently executing a method/property call,
    // innermost last. Non-empty exactly while executing inside a class
    // member's body; find_variable consults its back()'s fields instead of
    // the real module scope while it is non-empty (see find_variable), and
    // an unqualified call (parse_primary_base/parse_call_statement) checks
    // its back()'s class for a sibling method/property before falling back
    // to an "undeclared" error, so a method can call another method of its
    // own class -- including itself, for recursion -- without an explicit
    // `Me.` qualifier. A std::deque for the same pointer-stability reason
    // scopes_ is one: an inner call's pushed InstanceData must never be
    // invalidated by an outer call's later, unrelated container growth
    // (moot for a deque, unlike a vector).
    // A procedure of a standard module pushes nullptr: the names of the class
    // that called it mean nothing there.
    std::deque<InstanceData*> instance_scopes_;
    std::vector<std::string> enum_names_;
    std::deque<std::string> udt_sources_;
    std::vector<std::string> udt_names_;
    bool bare_call_arguments_{};
    // The next parse_call_argument_list is for a procedure of the program:
    // bare array arguments are left where they are (see lent_array).
    bool defer_array_arguments_{};
    // Arrays lent to a ByRef array or Variant parameter while the procedure
    // runs: the caller's variable (empty meanwhile) and the parameter that
    // holds the elements. A lookup of the caller's variable reaches the
    // parameter. An alias is a second parameter given the same array: it
    // reaches the first and gives nothing back. A parameter given an array in a
    // record is an alias of that.
    struct LentArray {
        Value* variable{};
        Value* parameter{};
        bool alias{};
        bool to_variant{};
        bool in_record{};  // `parameter` is the array of the record itself
    };
    std::vector<LentArray> lent_arrays_;
    // Whether the variable is a Variant parameter that stands for an array of
    // the caller: it takes only what that array takes.
    [[nodiscard]] bool stands_for_array(const Value* variable) const;
    // Whether the array is one in a record that a parameter stands for.
    [[nodiscard]] bool reaches_record_array(const Value* array) const;
    bool udt_array_{};
    std::size_t fixed_string_length_{};
    std::optional<Value> app_instance_;
    bool retry_statement_{};
    std::unordered_set<const char*> identifier_statements_;
    std::unordered_map<const char*, bool> append_eligibility_;
    // Set when the current statement read a Variant variable: Variant
    // arithmetic that overflows is promoted (Integer -> Long -> Double) instead
    // of raising Overflow.
    // Records that `value`, read from a Variant, took part in the statement's
    // expression, so mixed comparisons and arithmetic follow Variant rules.
    void note_variant_value(const Value& value) noexcept;
    std::string err_help_file_;
    Integer err_help_context_{};
    // What `Set e = Err` gives; made when it is first asked for.
    std::optional<Value> err_object_;
    bool variant_operand_seen_{};
    // Starts a new operand: the flag of what was seen so far is returned and
    // cleared, so that the operand's own Variants can be told apart.
    [[nodiscard]] bool take_variant_scope() noexcept {
        const bool saved = variant_operand_seen_;
        variant_operand_seen_ = false;
        return saved;
    }
    // Arguments already evaluated for the next library function call (native
    // programs call the library with values instead of source text).
    std::vector<Value>* preset_arguments_{};
    bool vb_number_spacing_{};
    std::map<std::string, std::string> app_properties_;
    // `.res` file behind LoadResString/LoadResData (REQ-0287) and its parsed
    // entries, read on first use.
    std::string resource_file_;
    // Referenced type libraries and the library names they define.
    std::vector<std::string> type_libraries_;
    std::set<std::string> type_library_names_;
    void register_type_libraries();
    struct ResourceEntry {
        std::uint32_t type_id{};
        std::string type_name;
        std::uint32_t name_id{};
        std::string name_text;
        std::uint16_t language{};
        std::string data;
    };
    bool resources_loaded_{};
    std::vector<ResourceEntry> resources_;
    [[nodiscard]] bool load_resources();
    std::string app_source_storage_;
    bool pending_static_procedure_{};
    bool pending_friend_procedure_{};
    bool variant_string_seen_{};
    bool variant_number_seen_{};
    bool integer_literals_are_integer_{true};
    bool pending_lazy_new_{};
    std::string current_class_scan_name_;
    // Public Enum/Const members declared in class modules.
    std::unordered_map<std::string, Value> global_class_constants_;
    // While the declarations are scanned: the constants every module sees
    // (named_constants_ afterwards, for `Enum.Member`), and those of each class
    // module by its name (scan_program_constants).
    Scope program_constants_;
    Scope named_constants_;
    std::unordered_map<std::string, Scope> class_constants_;
    Scope* scanned_class_constants_{};
    // By the constants of a class: the members of its Enums (`own.two`).
    std::map<const Scope*, std::set<std::string>> class_enum_members_;
    // REQ-0238 error-handling state.
    Integer err_number_{};
    Integer erl_{};      // the last numbered line executed (VB's Erl)
    Integer err_erl_{};  // the numbered line the pending error occurred on
    std::string err_description_;
    std::string err_source_;
    bool jump_pending_{};
    std::size_t jump_target_{};
    // REQ-0236 With-block state.
    std::unordered_map<std::string, Value> with_slots_;
    std::vector<Value> held_objects_;  // see hold_object
    std::size_t held_base_{};          // where the running procedure's start
    std::size_t statement_depth_{};    // statements that are running
    Scope with_scope_;
    std::vector<std::string> with_names_;
    std::size_t with_counter_{};
    // REQ-0206: the innermost currently-executing call's own ProcedureDef,
    // so a `Static` statement inside its body can find (and later copy a
    // value back into) that exact definition's persistent `statics` Scope.
    // A plain pointer with save/restore around each call in
    // invoke_definition, mirroring execute_/offset_/source_ -- procedure
    // calls nest but are never concurrent, so there is never more than one
    // "current" definition to restore per returning call.
    const ProcedureDef* current_procedure_def_{};
    DebugHook* debug_hook_{};
    // While the debugger looks at an outer frame: that frame's index in
    // scopes_, and the scopes_ size it applies at (a call made by the
    // expression pushes its own scope, which is then the current one).
    std::size_t debug_scope_{static_cast<std::size_t>(-1)};
    // The debugger was told of the pending run-time error.
    bool debug_error_reported_{};
    std::size_t debug_scope_size_{};
    std::string output_;
    // The text of every message box shown, for the `messages` script command.
    std::vector<std::string> message_log_;
    bool has_output_line_{};
    bool output_line_open_{};
    bool discard_print_{};
    std::string debug_output_;
    bool pending_next_comma_{};
    bool strict_declarations_{};
    // Project mode: Option Explicit holds only inside these ranges of the
    // main source (REQ-0283); a class module uses its own text.
    bool per_module_explicit_{};
    bool per_module_compare_{};
    std::vector<std::pair<std::size_t, std::size_t>> compare_text_ranges_;
    std::vector<std::pair<std::size_t, std::size_t>> explicit_ranges_;
    std::map<std::string, std::string> settings_;
    std::unordered_set<std::string> module_names_;
    // The identifier read last when a module's name stood before it, and
    // where it is: read again from there, it still means the module's.
    // Or the name of an Enum of the class whose code runs.
    struct Qualified final {
        std::string name;
        bool of_own_enum{};
    };
    Qualified of_module_;
    const char* of_module_at_{};
    bool end_requested_{};
    std::map<Integer, OpenFile> files_;
    std::vector<std::string> dir_matches_;
    std::size_t dir_index_{};
    Integer last_dll_error_{};  // Err.LastDllError
    bool dir_active_{};         // a Dir(pattern) search that has not ended
    bool execute_{true};
    bool allow_declarations_{true};
    bool constant_expression_{};
    bool module_body_started_{};
    bool option_explicit_{};
    bool option_compare_set_{};
    bool option_compare_text_{};
    // REQ-0226: `Option Base 1` (default `0`, matching VB6's own
    // undeclared default). Only ever changes the lower bound a *bound-
    // less* dimension gets (`Dim arr(n)` meaning `<base> To n`); a
    // `<lower> To <upper>` dimension always uses its own explicit
    // `<lower>` regardless of this setting, and a `ParamArray`'s array is
    // always `0`-based no matter what `Option Base` says (a real,
    // documented VB6 exception, not an oversight).
    bool option_base_set_{};
    bool option_base_one_{};
    std::size_t do_depth_{};
    bool exit_do_requested_{};
    std::size_t for_depth_{};
    bool exit_for_requested_{};
    std::size_t procedure_depth_{};
    const char* stack_base_{};
    std::size_t stack_budget_{};
    std::size_t max_procedure_depth_{
        64U};  // raised when running on a large stack
    bool exit_sub_requested_{};
    // Set by Return: the running GoSub routine ends (blocks unwind as for
    // Exit Sub, which is also set until run_gosub takes it back).
    bool gosub_return_requested_{};
    // ON KEY(n) GOSUB: the offset of each key's handler (ADR-0011).
    std::unordered_map<int, std::size_t> key_handlers_;
    bool exit_function_requested_{};
    // Rnd/Randomize generator state. 327680 is the verified default seed of
    // the reference VB6 6.00.8176 runtime's Rnd generator (confirmed against
    // a local probe: the first Rnd() call from this seed is 0.7055475,
    // matching the well-known VB6 fingerprint value).
    std::uint32_t rnd_state_{327680U};
    float rnd_last_value_{};
    wfc::Evaluation error_;
};

}  // namespace wfc::detail

#endif  // WFC_INTERPRETER_INTERPRETER_HPP
