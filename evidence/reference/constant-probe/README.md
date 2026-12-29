# Constant probe

**Content type:** Reference evidence

A project that Visual Basic 6 compiled and ran: 1,035 answers about constants.
Eight constants, one of each type (Boolean, Byte, Integer, Long, Single,
Double, Currency, Date), stand on both sides of every operator in a `Const`
without a type, under unary `-` and `Not`, and in a `Const ... As <type>` of
each type that can hold them. The rest declares constants from texts and
numbers that must be rounded, and uses Currency and Date constants in
`Select Case`. Each line gives the type and the value. The answers of VB6 are in `vb6-reference.txt`; the
rule is in REQ-0157.

WFC gives every line but one, in the interpreter and in native code
(`TC-REQ0157-constant-probe-interpret` and `-native`). The native test runs
`wfc run --native`, so it fails if the compiler refuses the project.

The one line, in `known-differences.txt`, is `7 / 12.3456@`: VB6 shows
0.567003628823224 and WFC 0.567003628823225, which is the nearest Double
(0.56700362882322453) rounded to 15 digits.

To measure again: copy the project to an empty folder, give the files CRLF
line ends, compile with `VB6.EXE /make ConstantProbe.vbp` (no elevation), run
`ConstantProbe.exe` from its folder and copy `constant-probe.txt` to
`vb6-reference.txt`.

Not covered: a Date constant joined with a text (`"x" & #1/2/2000#`) or
declared `As String`. Its text follows the settings of the PC, so the compiler
refuses it and the interpreter runs the project.

A constant of the project as the default of an `Optional` parameter is left
out: VB6 and compiled code take it, the interpreter refuses it ("undeclared
variable").
