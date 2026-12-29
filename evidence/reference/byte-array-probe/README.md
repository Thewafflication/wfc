# Byte array probe

**Content type:** Reference evidence

A project that Visual Basic 6 compiled and ran: 210 small procedures about
Byte arrays in Variants, as function results, in properties and as arguments,
about arrays of every type given to `ByRef v As Variant` (`Bytes4.bas`), about
Property Let procedures that take an array (`Bytes5.bas`) and about arrays of
fixed size in records used as a whole (`Bytes6.bas`).
Each reports through `Say` and `SayV` (the type and value of a Variant), and
the probe records what it said, or the error that stopped it
(`|err<number>:<description>`). The answers of VB6 are in `vb6-reference.txt`;
the rules are in REQ-0247.

WFC gives every line, in the interpreter and in native code
(`TC-REQ0247-byte-array-probe-interpret` and `-native`). The native test runs
`wfc run --native`, so it fails if the compiler refuses the project instead of
falling back to the interpreter.

To measure again: copy the project to an empty folder, give the files CRLF
line ends, compile with `VB6.EXE /make ByteArrayProbe.vbp` (no elevation), run
`ByteArrayProbe.exe` from its folder and copy `byte-array-probe.txt` to
`vb6-reference.txt`.

Not covered:

- VB6 does not compile `Len` or `LenB` of an array variable or of a function
  that returns an array.
- `v = w` with arrays in both Variants is error 13 in VB6; WFC compares them.
- `o.Held(0)`, with `o As Object` and an array in the property, is error 451
  in VB6.

Measured, but not in the project:

- VB6 does not compile `k.Data = b` when `b` has a fixed size or elements of
  another type ("Can't assign to array"), nor `k.Names(1) = Split(text)` ("Type
  mismatch: array or user-defined type expected").
- VB6 does not compile an array of fixed-length Strings as a Variant, not even
  for `TypeName` ("Can't assign or coerce array of fixed-length string or
  user-defined type to Variant").

WFC differs:

- `v = c`, with an array in `c`, where `v` stands for an array of fixed size:
  VB6 raises no error and clears the elements. WFC copies the elements when
  there are as many, and else changes nothing.
- In native code a procedure that changes the caller's array by its own name
  does not see that in `v` until it returns, nor the other way round. Both
  changes are in the array afterwards. In VB6 and the interpreter they are the
  same memory.
