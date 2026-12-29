# Statement probe

**Content type:** Reference evidence

Small programs were run under Visual Basic 6: each snippet of `snippets.txt`
is the body of a procedure that reports through `Say` and `SayV` (the type
and value of a Variant), and the probe records what it said, or the error that
stopped it (`|err<number>:<description>`; `|propagated...` when an error
leaves the procedure unhandled). The answers are in `vb6-reference.txt` (1,164
lines); the rules that came out of them are REQ-0320.

`scripts/New-StatementProbe.ps1` writes the project into this folder from
`snippets.txt` and `classes.txt` (classes with properties, events and an
interface, an enum, user-defined types; the generated files are not committed). To add a snippet, add
a `@@ name` block to `snippets.txt`, generate, compile the project with
`VB6.EXE /make` (no elevation: see `../argument-probe`), run
`StatementProbe.exe` from its folder and copy `statement-probe.txt` to
`vb6-reference.txt`. VB6 refuses some programs at compile time (a label named
`Fix`, an Integer passed by reference to a Long), so those cannot be probed.

Not covered yet: `InStr` and `Like` by text with letters that stand for two (`InStr("straﬂe", "ss")` is 5 and `"ﬂ" Like "ss"` is True in Visual Basic), `LSet` between two records of different types (Visual Basic copies the bytes; WFC copies only records of one type), the order in which named arguments are evaluated (Visual Basic evaluates them in the order of the parameters, WFC in the order they are written), three answers of the compiled program that come from its native-code compiler skipping an overflow check and not from the language (a Double too large for a Single is stored as infinity, `20 * 20` on two Bytes gives 144, and `-i` of the Integer -32768 stays -32768; WFC raises overflow for all three, as the maintainer decided on 2026-11-16), an array that is locked (`ReDim` or `Erase` inside `For Each` over it or inside `With` of one of its elements is error 10 in Visual Basic; WFC does not lock arrays), the order in which a compiled program evaluates operands whose type it knows (measured: the right operand of `+`, `*` and `/` first when both are typed function results, so `FqLL(1) + FqLL(2)` calls 2 before 1 and `x = Fn() + Err.Number` reads `Err.Number` before the call; a typed variable is read after a call on its right; the value before the index in `a(i) = v`; the end value of `For` before its start; Variant and String operands left to right, as WFC does all of them), the `For` loop whose bounds failed under `On Error Resume Next` (Visual Basic runs its body without counting), `Select Case` of a String expression that failed (its test is then `""`; WFC matches no Case), `5 Mod 0` as a
constant expression (Visual Basic does not stop), the entries of `Option Base`
and `Option Compare` modules.

The interpreter reproduces every line (`TC-MP0002-statement-probe-interpret`).
Compiled code reproduces all but 14 (`-native`, which runs `wfc run --native`
and so fails if the compiler refuses the project). These 14 are listed in
`known-differences-native.txt`; there

- `For Each` over a Collection or a Dictionary lists what it held when the loop
  began, not what the body adds;
- `CLng` and `CStr` of a Variant that holds an error value are error 13;
- `o = c` without `Set`, with `o` Nothing, is error 450 and not 91;
- `VarType` gives 9 for an object with a default property, and for `Err`, not
  the type of the property; `Err` kept in a Variant does not follow `Err`;
- a `For` whose bound failed under `On Error Resume Next` is skipped, where
  Visual Basic runs its body once;
- an Integer array in a Variant can be assigned to a Long array;
- `For Each` over a number or over Nothing gives other error numbers and does
  not enter the body.
