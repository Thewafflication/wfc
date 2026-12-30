# REQ-0320 — Statements, objects and errors behave as in Visual Basic 6

**Content type:** Project requirement

**Status:** Implemented

**Milestone:** MP-0010 — Distribution, Libraries and Command Line

**Source:** The owner's instruction that WFC behave exactly as Visual Basic 6
does, measured with `evidence/reference/statement-probe`.

**Depends on:** REQ-0319

## Requirement

Small programs (the snippets of `evidence/reference/statement-probe/snippets.txt`:
Collection and Dictionary, the Err object and error handling, loops and
branches, procedures, variables and literals, arrays, strings, dates, Rnd,
files, and classes with events, interfaces, enums and user-defined types) shall do what they do under Visual Basic 6.00.8176. 383 snippets were
run under Visual Basic 6 (the answers are in
`evidence/reference/statement-probe/vb6-reference.txt`); the rules that came
out of them:

- **The Err object.** `On Error` (every form), `Resume`, `Resume Next` and
  `Err.Clear` clear it; a procedure that ends while its handler runs clears
  it. An `On Error GoTo` inside a running handler does not arm a new handler.
  `Err.Raise` without a description or a source keeps the ones it has (and
  otherwise the standard text and the project name); a number beyond 65535 is
  error 5; a negative number without a description is "Automation error".
  `Err.Number`, `Err.Description`, `Err.Source`, `Err.HelpFile` and
  `Err.HelpContext` can be assigned. `Err.Source` of a run-time error is the
  name of the project. Error 35 reads "Sub or Function not defined".
- **Collection.** The key of `Add` must be a String (error 13 for a Null or a
  number); the items keep their type (an Integer stays an Integer); a
  `For Each` visits the items added by its body, but which item comes next is
  settled before the body runs, so one added while the last item is visited is
  not (a Dictionary does the same); a Variant that ran through the items is
  Empty after the loop.
- **For.** A Variant counter has the type that Visual Basic gives to the
  three values (an Integer for `1 To 3`, a Double for text); the overflow of a
  counter is error 6; a String that is a number is a bound.
- **Literals.** `-32768` is a Long and `-2147483648` a Double (`32768` and
  `2147483648` are a Long and a Double literal).
- **Statements.** `Mid(s, start) = t` with a start beyond the text is error 5;
  a `String * n` starts as `n` characters of code 0; `Name .Member` inside a
  `With` passes the member to the procedure `Name`; an object assigned without
  `Set` is error 91; `Open` of an empty name is error 75; `Loc` of a
  sequential file counts blocks of 128 bytes from 1.
- **Line breaks in printed text.** `Print #` and `Write #` write a CR or LF
  inside a String as it is (`"a" & vbCrLf & "b"` is `a` CR LF `b`, a lone
  `vbLf` stays a lone LF). For the print column (`,` zones, `Tab`,
  `Width #`) a CR returns to column 0, an LF leaves the column where it is,
  and the column carries on into the next `Print #` to the file.
- **Classes and types.** `VarType` of an object whose default property takes
  no argument is the type of that property's value (a Collection stays 9);
  calling a private member of an object is error 438; `Name (a) + 1` as a
  statement passes the whole expression; `Len` of a user-defined type is an
  Integer and counts a variable-length String as 4 bytes; `LSet` of one
  record to another copies it; `LSet` to a record of another type copies the
  bytes of the first in memory into the second, as many as both have (corpus
  285; a Boolean whose bytes are neither 0 nor -1 is True here, the number
  itself there).
- **Conversions.** `CLng`, `CInt` and the others read the number of an error
  value (`CVErr(11)` is 11), and `CStr` gives `Error 11`; assigning an error
  value to a Long or a String is error 13.
- **Assignment without `Set`.** `o = value` puts the value in the default
  property of the object that `o` holds; for Nothing it is error 91, whatever
  the value is. An object as the value gives its own default property, also in
  `o.Value = q`; one that has none, or needs an argument for it, and Nothing are
  error 13.
- **Arrays.** A dynamic array takes the array a Variant holds only when the
  elements are of the same type, else error 13 (an Integer array for a Long
  array, a Variant array for a String array, a Single array for a Double one).
- **Rnd.** `Rnd(negative)` seeds from the bits of the Single and steps once;
  `Randomize n` mixes the high word of the Double into the seed and keeps its
  lowest byte (the algorithm of MSVBVM60, as `rtcRandomNext` has it), so a
  program that calls `Randomize` with the same number twice may not repeat its
  numbers.
- **Errors in loop headers.** Under `On Error Resume Next` an error in the
  condition of `While`, `Do While` or `Do Until` enters the loop; one in the
  condition after `Loop` ends it; one in a bound of `For` runs the body once
  with the counter unchanged. `For Each` over Nothing is error 424, over a
  value that is no list 13, over an array without elements yet 92; when it is
  resumed the body runs once and `Next` is error 92. After `On Error GoTo`,
  `Resume Next` goes on in the same places, `Resume` runs the header again (the
  condition of `If`, `While`, `Do` or `Loop`, the bounds of `For`, the list of
  `For Each`, the value of `Select Case`, the values of a `Case`), and a handler
  that leaves the procedure runs nothing of the block.
- **The Err object.** `Err` as a value (`Set e = Err`, `TypeName(Err)`) is an
  `ErrObject` whose default property is `Number` (`VarType(Err)` is 3). It is
  one object (`Is`), and its properties can be set through a variable. Setting
  `Number` keeps the description and the source.
- **Recursion.** A procedure may call itself 100,000 levels deep (the stack of
  compiled programs and of the interpreter is sized for it).

## Verification

**Method:** Test

`TC-MP0002-statement-probe-interpret` and `-native` generate the probe
(`scripts/New-StatementProbe.ps1`), run it under WFC and compare all lines
with the reference.
