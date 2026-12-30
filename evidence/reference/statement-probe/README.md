# Statement probe

**Content type:** Reference evidence

Small programs were run under Visual Basic 6: each snippet of `snippets.txt`
is the body of a procedure that reports through `Say` and `SayV` (the type
and value of a Variant), and the probe records what it said, or the error that
stopped it (`|err<number>:<description>`; `|propagated...` when an error
leaves the procedure unhandled). The answers are in `vb6-reference.txt` (1,210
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
and `Option Compare` modules, a Collection whose last reference goes while
`For Each` runs over it (`Set c = Nothing` in the body ends the loop in Visual
Basic, whose enumerator does not hold the Collection; WFC lists the items that
are left), `Exit For` out of a `For Each` over a value that is no list, under
`On Error Resume Next` (the compiled program of Visual Basic hangs).

Compiled code reproduces every line (`TC-MP0002-statement-probe-native`, which
runs `wfc run --native` and so fails if the compiler refuses the project).
`known-differences-native.txt` therefore names no line; the file stays because
the list of the interpreter would count for compiled code without it.

The interpreter reproduces all but 5 (`TC-MP0002-statement-probe-interpret`),
listed in `known-differences.txt`; there

- a `For` whose bound failed is not entered again by `Resume`;
- the properties of `Err` cannot be assigned through a variable
  (`Set e = Err`, `e.Number = 7`), and two such variables are not the same
  object for `Is`;
- `o = value` without `Set` is error 91 for an `As Object` variable that holds
  an object with a default property.

The two lists for 32 bits also name `flow deep recursion`: a 32-bit process has
no room for the stack.
