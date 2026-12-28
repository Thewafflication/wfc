# Byte array probe

**Content type:** Reference evidence

A project that Visual Basic 6 compiled and ran: 100 small procedures about
Byte arrays in Variants, as function results, in properties and as arguments.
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

WFC differs: in native code, what a procedure changes in a `ByRef v As Variant`
parameter does not come back into a typed array that was passed for it in a
direct call (`Change b` with `b() As Byte`; late-bound calls are right). VB6
and the interpreter change `b`.
