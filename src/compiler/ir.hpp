#pragma once

// The intermediate representation of the native compiler (ADR-0008): a
// three-address code over frame slots. Every variable, parameter and temporary
// is a slot of eight bytes; a value is a 32-bit integer in the low half of its
// slot (Integer values are kept sign-extended, Boolean is -1 or 0). Back ends
// translate it without further analysis, so a back end stays small.

#include <cstdint>
#include <string>
#include <vector>

namespace wfc::compiler::ir {

enum class OperandKind {
    none,
    slot,       // value slot `index` of the current function's frame
    global,     // module-level variable `index`
    immediate,  // the constant `value`
    indirect,   // the value that slot `index` points to (a ByRef parameter)
    literal,    // the string literal `index` of the program (an immortal
                // string handle)
};

struct Operand final {
    OperandKind kind{OperandKind::none};
    std::int64_t value{};  // slot or global index, or the immediate
};

[[nodiscard]] inline Operand slot(const std::int64_t index) {
    return Operand{OperandKind::slot, index};
}
[[nodiscard]] inline Operand global(const std::int64_t index) {
    return Operand{OperandKind::global, index};
}
[[nodiscard]] inline Operand immediate(const std::int64_t value) {
    return Operand{OperandKind::immediate, value};
}
[[nodiscard]] inline Operand indirect(const std::int64_t index) {
    return Operand{OperandKind::indirect, index};
}
[[nodiscard]] inline Operand literal(const std::int64_t index) {
    return Operand{OperandKind::literal, index};
}

enum class Opcode {
    move,     // dst = a
    add,      // dst = a + b            (checked by `check`)
    sub,      // dst = a - b
    mul,      // dst = a * b
    divide,   // dst = a \ b            (error 11 when b is zero)
    modulo,   // dst = a Mod b
    negate,   // dst = -a
    bit_not,  // dst = Not a
    bit_and,  // dst = a And b
    bit_or,   // dst = a Or b
    bit_xor,  // dst = a Xor b
    compare,  // dst = -1 or 0 by `condition`
    // Floating point: a value is the eight bytes of an IEEE double (a Single
    // is a double rounded to a float's precision); a literal is an immediate
    // holding the bits.
    fadd,            // dst = a + b            (error 6 on overflow)
    fsub,            // dst = a - b
    fmul,            // dst = a * b
    fdivide,         // dst = a / b            (error 11 when b is zero)
    fnegate,         // dst = -a
    fcompare,        // dst = -1 or 0 by `condition`
    int_to_double,   // dst = double(a), a 32-bit integer
    round_single,    // dst = a rounded to a Single
    narrow,          // dst = a, error 6 unless it fits an Integer
    address,         // dst = the address of a (a slot or a global)
    pointer_add,     // dst = a (a slot holding a pointer) + the immediate b
    check_error,     // to `target` when a run-time error is pending
    jump,            // to `target`
    branch_zero,     // to `target` when a is 0
    branch_nonzero,  // to `target` when a is not 0
    label,           // the label `target` is here
    call,            // dst = callee(args); `target` is the function index
    runtime,         // runtime service `target` with args
    print_text,      // writes the string `target` of the program
    ret,             // returns the function's result slot
};

enum class Check {
    none,
    byte,   // the result must be 0 to 255
    int16,  // the result must fit an Integer
    int32,  // the result must fit a Long
};

enum class Condition {
    equal,
    not_equal,
    less,
    less_equal,
    greater,
    greater_equal
};

// Runtime services reachable from generated code. The numbering is the
// layout of the entry table of the loader (`NativeRuntimeApi`), so changing
// it changes the table version.
enum class Service : int {
    print_number = 0,   // (int32)
    print_boolean = 1,  // (int32)
    print_text = 2,     // (const char*, int32 length)
    print_newline = 3,  // ()
    raise_error = 4,    // (int32 VB error number); does not return
    end_program = 5,    // (); the End statement; does not return
    // Strings: a handle is a pointer to a reference-counted byte string; the
    // null handle is the empty string. Literals are immortal.
    print_string = 6,          // (handle)
    string_concat = 7,         // (a, b) -> new handle
    string_assign = 8,         // (handle* variable, handle value)
    string_release = 9,        // (handle)
    string_addref = 10,        // (handle)
    string_length = 11,        // (handle) -> int32
    string_compare = 12,       // (a, b) -> -1, 0 or 1
    string_left = 13,          // (s, n) -> new handle
    string_right = 14,         // (s, n)
    string_mid = 15,           // (s, start, length or -1)
    string_upper = 16,         // (s)
    string_lower = 17,         // (s)
    string_trim = 18,          // (s)
    string_ltrim = 19,         // (s)
    string_rtrim = 20,         // (s)
    string_chr = 21,           // (int32) -> new handle
    string_asc = 22,           // (s) -> int32
    string_from_number = 23,   // Str: (int32) -> " 5" or "-5"
    string_from_integer = 24,  // CStr: (int32) -> "5"
    string_from_boolean = 25,  // (int32) -> "True" or "False"
    string_instr = 26,         // (start, s, t) -> int32
    string_space = 27,         // (n) -> new handle
    print_double = 28,         // (double, int digits)
    string_from_double = 29,   // (double, int digits, int sign space) -> handle
    double_to_long = 30,       // (double) -> int32, rounded; error 6 if too big
    math_function = 31,        // (int which, double) -> double: MathFunction
    double_sign = 32,          // (double) -> -1, 0 or 1
    // Arrays: a handle is a pointer to a reference-counted array object; the
    // null handle is an array that has no elements yet (error 9 on access).
    array_redim = 33,     // (handle* var, kind|fixed, dims, int64* bounds,
                          //  preserve, element size, string offsets);
                          //  bounds are lower, upper per dimension; kind 3 is
                          //  a record whose size and String offsets (a count
                          //  then the offsets, as int32) follow
    array_element1 = 34,  // (handle, i) -> address of the element
    array_element2 = 35,  // (handle, i, j)
    array_element3 = 36,  // (handle, i, j, k)
    array_bound = 37,     // (handle, dimension from 1, 0 lower or 1 upper)
    array_release = 38,   // (handle)
    array_erase = 39,     // (handle* var)
    // The error state. A raised error sets the pending flag (generated code
    // tests it after every operation that can fail); a handler clears it.
    error_number = 40,       // () -> int32, Err.Number
    error_description = 41,  // () -> new handle, Err.Description
    error_source = 42,       // () -> new handle, Err.Source
    error_clear = 43,        // (), Err.Clear
    error_raise = 44,        // (number, source handle, description handle)
    error_acknowledge = 45,  // (), a handler took over: the flag is cleared
    print_zone = 46,         // (), a comma in Print: to the next 14-column zone
    double_power = 47,       // (double, double) -> double: a ^ b
    // Variants (ADR-0009): a handle to a reference-counted box that holds an
    // interpreter Value; the null handle is Empty. A service that fails sets
    // the pending error and returns the null handle or 0.
    variant_from_long = 48,     // (int32) -> new handle
    variant_from_integer = 49,  // (int32) -> new handle, an Integer (Int16)
    variant_from_double = 50,   // (double) -> new handle
    variant_from_single = 51,   // (double) -> new handle, a Single
    variant_from_string = 52,   // (string handle) -> new handle
    variant_from_boolean = 53,  // (int32) -> new handle
    variant_null = 54,          // () -> new handle holding Null
    variant_assign = 55,        // (handle* variable, handle value)
    variant_release = 56,       // (handle)
    variant_addref = 57,        // (handle)
    variant_binary = 58,        // (VariantOp, a, b) -> new handle
    variant_negate = 59,        // (a) -> new handle
    variant_not = 60,           // (a) -> new handle
    variant_to_long = 61,       // (handle) -> int32
    variant_to_double = 62,     // (handle) -> double
    variant_to_string = 63,     // (handle) -> new string handle
    variant_to_boolean = 64,    // (handle) -> -1 or 0
    variant_print = 65,         // (handle)
    variant_type_name = 66,     // (handle) -> new string handle
    variant_var_type = 67,      // (handle) -> int32
    variant_is_numeric = 68,    // (handle) -> -1 or 0
    // Objects of compiled classes (ADR-0009). A handle points to a block with
    // a 16-byte header (reference count, class record) and the fields behind
    // it; the null handle is Nothing. A class record is a literal of the
    // program (`Class::record`), see `HandleKind`.
    object_new = 69,      // (class record) -> new handle, fields zeroed
    object_addref = 70,   // (handle)
    object_release = 71,  // (handle): Terminate runs when the count reaches 0
    object_assign = 72,   // (handle* variable, handle value)
    object_check = 73,    // (handle): error 91 when it is Nothing
    object_is = 74,       // (a, b) -> -1 when they are the same object
    object_is_null = 75,  // (handle) -> -1 for Nothing
    // The address of element `index` of a fixed array inside a record:
    // (base, index, lower bound, count, element size); error 9 outside.
    inline_element = 76,  // -> pointer
    // A function of the VBA library with Variant arguments: (name literal,
    // count, block of argument handles read upward in memory) -> new handle.
    variant_call = 77,
    variant_missing = 78,     // () -> new handle: an omitted Optional Variant
    variant_is_missing = 79,  // (handle) -> -1 for the omitted argument
    array_count = 80,         // (handle) -> number of elements
    array_flat_element =
        81,          // (handle, index from 0) -> address of the element
    randomize = 82,  // (has seed, seed double, is Timer)
    // Objects in Variants and Variant arrays.
    variant_from_object = 83,  // (object) -> new handle (Nothing allowed)
    variant_to_object = 84,    // (handle) -> new object reference
    variant_array_count = 85,  // (handle) -> number of elements, 0 for none
    variant_array_item = 86,   // (handle, index from 0) -> new handle
    string_like = 87,          // (text, pattern) -> -1 or 0
    object_is_class = 88,      // (handle, class record) -> -1 or 0
    string_mid_assign = 89,    // (handle* variable, start, length or -1, text)
    variant_from_byte = 90,    // (int32) -> new handle, a Byte
    // A statement the shared runtime runs: (template literal, count, block of
    // argument handles, block of result handles, mask of the arguments that
    // are Variant variables).
    engine_statement = 91,
    // Objects of the engine (forms, controls) reached by name, late bound.
    host_global = 92,  // (name literal) -> new handle
    // The name carries the names of the arguments: "add(,qty)".
    variant_member_get = 93,  // (object, name literal, count, block) -> handle
    variant_member_put = 94,  // (object, name, count, block, value, is Set)
    variant_is = 95,          // (a, b) -> -1 when they are the same object
    variant_type_of = 96,     // (object, class record) -> -1 or 0
    variant_items = 97,       // (object) -> new handle: a Variant array
    run_forms = 98,           // () shows the startup form and runs the events
    // The arguments of a call made from the shared runtime into a member of a
    // compiled class (its thunk): how many, the i-th (new handle), and a
    // by-reference argument's new value.
    thunk_count = 99,  // () -> count
    thunk_arg = 100,   // (i) -> new handle
    // (i, handle), or (-1 - i, array): the elements from the i-th on.
    thunk_store = 101,
    host_new = 102,      // (form name literal) -> new handle: a new form
    array_assign = 103,  // (array* variable, array) copies the array
    // Events (`RaiseEvent`, `WithEvents`): the sinks of an object are
    // registered by the prefix of their handlers ("m_" for m_Event).
    events_attach = 104,  // (source, sink, prefix literal)
    events_detach = 105,  // (source, sink, prefix literal)
    raise_event = 106,    // (source, event name literal, count, block)
    string_fixed = 107,   // (text, length) -> new string: cut or padded
    trace_call = 108,     // (name literal) a procedure starts (a debugging aid)
    // (array* variable, variant, element kind | ArrayResult << 8): error 13
    // when the array is not of the type given (0: any array will do).
    array_from_variant = 109,
    // A record handed to a routine of a DLL: made into a value of the shared
    // runtime and read back (descriptor literal, record address[, value]).
    udt_to_engine = 110,
    udt_from_engine = 111,
    print_tab = 112,  // (column) Tab(n) in Print
    print_spc = 113,  // (count) Spc(n) in Print
    // (array, type code | kArrayShapeOnly) -> new handle: the array as a
    // Variant.
    array_to_variant = 114,
    // Err.Raise with a help file and context, and Err.HelpFile/HelpContext.
    error_raise_help = 115,    // (number, source, description, file, context)
    error_help_file = 116,     // () -> new handle
    error_help_context = 117,  // () -> int32
    array_from_string = 118,   // (array* byte array, string): its UTF-16 bytes
    string_from_array = 119,   // (byte array) -> new string
    // The events of an object of the runtime reach the handlers of an
    // object (`WithEvents` on a COM object).
    engine_events_attach = 120,  // (variant source, sink, prefix literal)
    engine_events_detach = 121,  // (variant source)
    variant_nothing = 122,       // () -> new handle holding Nothing (an Object)
    // `Stop`: breaks under a debugger, ends the program otherwise.
    stop_statement = 123,  // ()
    // `Debug.Assert` found its condition False: breaks under a debugger.
    assertion_failed = 124,  // ()
    // `Err.Number = n` and the other properties of Err (field 0 Number,
    // 1 Source, 2 Description, 3 HelpFile, 4 HelpContext).
    error_assign = 125,  // (field, number, text)
    // `AddressOf Proc`: the address a DLL routine calls (name literal, how
    // each parameter is passed literal) -> Long.
    callback_address = 126,
    // The value an assignment without Set takes: the default member of an
    // object (value) -> new handle.
    variant_let = 127,
    // The value of `Set` (value, error number for what is no object) -> new
    // handle.
    variant_set = 128,
    // The arguments of a thunk from the i-th on, as the array a ParamArray
    // takes: (i) -> new array handle (ActiveX DLLs, ADR-0015).
    thunk_rest = 129,
    // An array of records as the array a Variant holds (handle, descriptor)
    // -> new handle, and back (variable address, value, descriptor).
    records_to_variant = 130,
    records_from_variant = 131,
    // An object on its way into a variable of a class of the project:
    // (object, class record); error 13 when it is of another class.
    object_fits = 132,
    // What a ByRef Variant parameter left for a typed variable: (address,
    // kind | length of a fixed string << 8, handle). It also runs when the
    // procedure failed: the error stays then, whatever the conversion does.
    variant_store = 133,
    // What a ByRef Variant parameter leaves for an object variable given to it:
    // (value before, value after) -> new handle of the object to store. A value
    // that is no object goes to the default member of the one before.
    variant_take_back = 134,
    // What the procedure left in an element of its ParamArray: (array handle,
    // index) -> new handle.
    rest_item = 135,
    // The zero of a Date (1), Currency (2) or Decimal (3) that was never
    // stored: (kind) -> handle the runtime keeps.
    variant_zero = 136,
    // What a function declared `As Byte()` keeps when a value is assigned to
    // its name: (value, ArrayResult) -> new handle of the array; error 13 when
    // the value is no array of that type. With `kArrayResultStart` it is the
    // array without elements that the function starts with, and there is no
    // value.
    array_result = 137,
    // A whole array given to a ByRef Variant parameter: (Variant* place,
    // array* variable, lent_array_code, arrays of this call lent before it).
    // The place gets a Variant with the array until `array_return`.
    array_lend = 138,
    // (Variant* place, the Variant it holds now): what the procedure changed
    // goes back into the array.
    array_return = 139,
    // Before a ByRef Variant parameter gets another value: (Variant* place,
    // value, -1; or -3 for Set); before ReDim of it: (place, 0, ArrayResult of
    // the type given, or -2). An array of a fixed type takes no other (458,
    // 13), one of fixed size no other bounds (10).
    lent_array_check = 140,
    // An array of fixed size in a record as a whole: (its first element, flags
    // as for array_redim, first index, number of elements, record size, record
    // descriptor) -> its handle, which stands before the elements in the
    // record (`kInlineArrayHeader`).
    array_in_place = 141,
    // The end of a `For Each` over an object: (object, items visited) -> new
    // handle: its items as `variant_items` gives them when the body may have
    // added some, else the null handle.
    variant_items_more = 142,
    // The argument of a conversion function (value, as text) -> new handle:
    // an error value gives its number (`CLng`) or its text (`CStr`), any other
    // value stays.
    variant_error_value = 143,
    // `VarType` (value) -> int32: an object of a class with a default member
    // gives the type of that.
    variant_value_type = 144,
    // `o = value` without Set for an object variable: (the object, value) puts
    // the value in the default member; error 91 for Nothing.
    variant_let_default = 145,
    // (object): one whose Class_Initialize failed goes away without its
    // Class_Terminate.
    object_discard = 146,
    count = 147,
};

struct Instruction final {
    Opcode op{Opcode::move};
    // The source line of the statement this came from (0: none), in the text
    // of the function's module (ADR-0013: line tables for debuggers).
    std::uint32_t line{};
    Operand dst;
    Operand a;
    Operand b;
    Check check{Check::none};
    Condition condition{Condition::equal};
    int target{};
    // Where an error of this arithmetic goes (-1: the function's own place).
    int error_target{-1};
    // `move` copies eight bytes; `call` and `runtime` store an eight-byte
    // result (a string handle) instead of four.
    bool wide{};
    // Bit i set: argument i is a double (passed in an SSE register); the
    // result of a call or service is a double.
    std::uint32_t double_args{};
    bool double_result{};
    std::vector<Operand> args;
};

// A field or element that holds a counted handle, as the class records and
// the descriptors of record arrays name it.
enum class HandleKind : int { string = 0, variant = 1, object = 2, array = 3 };

// The member name that makes `variant_member_get` a CallByName: the arguments
// are the name, the call type and those of the member.
inline constexpr const char* kCallByNameMark = "\002callbyname";

// The offset of the fields behind the header of an object.
inline constexpr int kObjectHeader = 24;

// A class: its record is a literal of the program holding int32 values: the
// size of the fields, the image offset of Class_Terminate (-1 for none;
// filled in by the back end), a count, the length of the class name,
// (offset, HandleKind) pairs and the name.
// A member the shared runtime can call: its thunk (a function of one object
// that fetches its arguments with the thunk services). The record holds, after
// the name, a count and for each member the length of its key ("call:name",
// "get:name", "let:name" or "set:name"), the image offset of the thunk (patched
// in at `patch_at` bytes into the record) and the key.
struct ClassMember final {
    std::string key;
    int function{-1};
    std::size_t patch_at{};
};

struct Class final {
    std::string name;
    std::string display_name;
    int record{-1};     // the literal that holds the record
    int terminate{-1};  // the function of Class_Terminate
    std::vector<ClassMember> members;
};

// The element type of the array that a function gives (`array_result`).
enum class ArrayResult : int {
    other = 0,  // records, objects of a class: any array will do
    integer = 1,
    byte = 2,
    boolean = 3,
    object = 4,
    long_integer = 5,
    single_precision = 6,
    double_precision = 7,
    string = 8,
    variant = 9,
    date = 10,
    currency = 11,
};
inline constexpr int kArrayResultStart = 0x100;

// The bytes before the elements of an array of fixed size in a record, where
// the runtime puts the header of an array (see `array_in_place`).
inline constexpr int kInlineArrayHeader = 56;

// What `array_lend` has to know of the array: the type of the elements and
// how compiled code holds them (the kinds of `array_from_variant`).
[[nodiscard]] constexpr int lent_array_code(const ArrayResult type,
                                            const int element_kind) {
    return static_cast<int>(type) | (element_kind << 8);
}

// Added to the type code of `array_to_variant`: the Variant gets the type and
// the bounds of the array but no elements (for `TypeName(bytes)`).
inline constexpr int kArrayShapeOnly = 0x100;

// The operator of the `variant_binary` service.
enum class VariantOp : int {
    add = 0,
    subtract = 1,
    multiply = 2,
    divide = 3,
    integer_divide = 4,
    modulo = 5,
    concatenate = 6,
    power = 7,
    equal = 8,
    not_equal = 9,
    less = 10,
    greater = 11,
    less_equal = 12,
    greater_equal = 13,
    logical_and = 14,
    logical_or = 15,
    logical_xor = 16,
    equivalence = 17,
    implication = 18,
    like = 19,
};

// The functions of the `math_function` service.
enum class MathFunction : int {
    square_root = 0,
    sine = 1,
    cosine = 2,
    tangent = 3,
    arctangent = 4,
    logarithm = 5,
    exponential = 6,
    floor = 7,
    truncate = 8,
    absolute = 9,
};

struct Parameter final {
    bool by_value{};
    bool wide{};       // eight bytes: a pointer (ByRef) or a string handle
    bool is_double{};  // a ByVal Single or Double
};

// A variable a debugger shows (ADR-0013): its name, the slot that holds it
// (for a ByRef parameter, the slot that holds its address) and its CodeView
// type (a built-in type index).
// What a variable is, for a debugger: a CodeView built-in type, a String
// handle, a user-defined type (an index into Program::debug_records), and
// `count` elements of it in place when it is a fixed array inside a record.
struct DebugType final {
    std::uint32_t builtin{};
    bool string{};
    bool variant{};  // a Variant handle (the runtime's boxed value)
    int record{-1};
    int object_class{-1};  // an object of a class: Program::debug_classes
    std::int64_t count{};
    // A handle to the runtime's array of elements of this type.
    bool array{};
    std::int32_t fixed_length{};  // `String * n`: n (shown, not read)
};

struct DebugLocal final {
    std::string name;
    std::int64_t slot{};
    bool by_reference{};  // the slot holds the variable's address
    DebugType type;
};

// A user-defined type as a debugger shows it: its fields and their offsets.
struct DebugField final {
    std::string name;
    std::int64_t offset{};
    DebugType type;
};

struct DebugRecord final {
    std::string name;
    std::int64_t size{};
    std::vector<DebugField> fields;
    bool opaque{};  // its layout is the runtime's (a form): a plain handle
};

// A module-level variable: the first of its global slots.
struct DebugGlobal final {
    std::string name;
    std::int64_t index{};
    DebugType type;
};

struct Function final {
    std::string name;
    // ADR-0013: the class or form whose text holds the procedure (empty: the
    // standard modules) and the procedure's name as written; empty for the
    // functions the compiler makes itself.
    std::string module;
    std::string spelling;
    std::uint32_t line{};  // the procedure's header line (0: none)
    std::vector<DebugLocal> locals;
    bool handles_errors{};  // it has `On Error`
    std::vector<Parameter> parameters;
    int slot_count{};
    int result_slot{-1};   // -1 for a Sub
    int error_label{-1};   // where a pending error goes (the end or a handler)
    bool result_wide{};    // the result is a string handle
    bool result_double{};  // the result is a Single or a Double
    std::vector<Instruction> code;
    int label_count{};
};

struct Global final {
    std::string name;
};

struct Program final {
    std::vector<Class> classes;
    std::vector<Function> functions;
    std::vector<Global> globals;
    std::vector<std::string> strings;
    int entry{-1};  // the function that starts the program
    // An ActiveX DLL: the function that releases its module-level variables
    // before its code goes away.
    int finish{-1};
    // ADR-0013: the user-defined types and module-level variables.
    std::vector<DebugRecord> debug_records;
    std::vector<DebugGlobal> debug_globals;
    // The classes in the order of `classes`: an instance is the runtime's
    // object header followed by the fields.
    std::vector<DebugRecord> debug_classes;
};

}  // namespace wfc::compiler::ir
