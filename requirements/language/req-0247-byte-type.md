# REQ-0247 — `Byte` type

## Statement

`Byte` (0–255) is a value type usable wherever `Integer`/`Long` are:
`Dim`/`Static`/`Const`/parameters/returns/fields/arrays. `CByte` returns a
`Byte`; `TypeName` is `Byte`, `VarType` is 17. Assigning a value outside
0–255 (after rounding) raises overflow (`WFC0009`, error 6). `Not` and
bitwise `And`/`Or`/`Xor` on two Bytes yield a Byte.

## Scope

Deliberate deviation: arithmetic (`+ - * / \ Mod`, unary minus) on a Byte
widens to `Long` (real VB6 keeps `Byte + Byte` a Byte and overflows at 255);
the result narrows back, with the range check, on assignment to a Byte
variable. Byte arrays passed to `Get`/`Put`, `StrConv` byte conversions, and
`For` with a Byte control variable are not covered.

A Byte array and text convert into each other as in VB6: a String gives its
bytes, an odd last byte included, to a Byte array, to a function or property
declared `As Byte()` and back. A Variant that holds a Byte array of one
dimension is text for the string functions, `&` and `String` parameters;
`LenB` gives the number of its bytes and `Len` half of it. Arrays of other
types are a type mismatch there. `UBound`, `LBound`, `TypeName`, `VarType`,
`IsArray` and reading one element do not copy the array.

An array of any type given to a `ByRef` Variant parameter is the caller's: what
the procedure does to its elements, `ReDim` and `Erase` reach the array, also
when the procedure ends with an error. The parameter takes only what the array
takes: `ReDim` of an array of fixed size is error 10 and to another type error
13, another value or an array of another type is error 458. A Property Let with
an array parameter gets a copy; an array of another type is error 13.

An array of fixed size in a record is an array like any other when it is used
as a whole (`r.Fixed`, `r.Fixed()`): as a value, in `LBound`, `UBound`,
`TypeName`, `Join`, `For Each`, `Erase`, `Put` and `Get`, and as an argument.
A `ByRef` array parameter that gets it is the array in the record itself.

## Verification

`tests/evaluator_tests.cpp`; `TC-MP0002-byte-cli`;
`TC-REQ0247-byte-array-probe-interpret` and `-native` (210 answers of VB6,
`evidence/reference/byte-array-probe`). The former test asserting
`Dim value As Byte` was rejected now uses an unknown type name.
