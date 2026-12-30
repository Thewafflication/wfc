# Named arguments and CallByName in Visual Basic 6

What late-bound calls with named arguments and `CallByName` do, recorded on
Windows 11 with Visual Basic 6 SP6 (`VB6.EXE /make P.vbp`, then `P.exe`, which
writes `probe.txt`).

- The folder itself: a class of the program (`C.cls`), `Scripting.Dictionary`
  and `Scripting.FileSystemObject`.
- `msxml/`: servers that WFC reaches through COM as well
  (`MSXML2.DOMDocument.6.0`, `ADODB.Stream`, `WScript.Shell`).

Line `n` of `snippets.txt` (from 0) is the procedure `Tn` of `M.bas` and gives
the result `n:` in `vb6-reference.txt`.

Measured:

- An unknown name is error 448 when the member exists, error 438 otherwise. A
  name for an argument that is given by position already is 448 for a class of
  Visual Basic and 450 for the Dictionary. A server without
  names (`msxml/`) gives 448 as well.
- `CallByName` takes the call types 1, 2, 3, 4 and 8; any other is error 438.
  Arguments go by reference. A Let or Set without a value is error 446,
  `Nothing` in place of the object error 5.
- Of an error that the member raises `CallByName` keeps the number only: the
  text is the one of Visual Basic. An HRESULT that stands for an error of
  Visual Basic gives that one (line 306), any other is error 440
  "Automation error"; a positive number over 65535 is error 5.

A class of Visual Basic:

- A member that is there but not of the kind asked for is error 450; one that
  is not there, `Private` or `Friend` is 438. A variable is no method (438).
- A required argument left out, by `o.Add(, 3)` or at the end, is error 449;
  one that only the names leave out (`o.Add(Qty:=4)`) is 450, and one argument
  too many is 450.
- A property without parameters that is given arguments, or a value when it has
  no Property Let, passes them to the default member of the object it gives:
  error 451 when it gives no object, 438 for `Nothing`. A value for an Object
  variable that holds nothing is error 91.
- `Set` of something that is no object is error 13. A Let of an object takes
  its default value; without one it is error 13 for a type other than Variant,
  as Null is.
- A Variant given by reference takes a value of any type; a typed variable
  converts it, with error 13 when that fails.

The Dictionary is a server of its own: a wrong call type is 438 there, a value
for its read-only `Count` 450, as is a call with too few arguments. A
Collection has methods only (its `Count` too), and late bound an index that it
does not have is error 5, not 9.

What comes back in arguments by reference, late bound and early bound:

- A variable given for a parameter of a fixed type must be of exactly that type
  in a late-bound call: any other, a Variant too whatever it holds, is error 13.
  A value, an expression, `(x)` or a field reached through an object is
  converted instead. An object parameter takes only objects.
- A variable of a fixed type given for a Variant parameter, or for an element of
  a `ParamArray`, takes back what the procedure left, converted. An object for
  it is error 13. A value for a variable declared as an object is a Let on the
  default member of the object it holds: error 91 for `Nothing`, 438 when the
  class has none, 450 for a Dictionary or a Collection.
- A `String * n` takes back the text too, cut or filled to its length, a field
  of a record and an element of an array as any variable does.

Objects where a value is wanted (operators, `&`, conversions, the functions of
the library, an index, `Select Case`, `Like`, `For`):

- The default member of the object is read. A class without one is error 438, a
  Dictionary or a Collection 450, `Nothing` 91, but 13 for a `Nothing` that a
  Variant holds in an arithmetic or logical operation, in `&` and in `Abs`.
- An element of an `As Object` array that was never set is `Nothing`, also after
  `Erase` and `ReDim Preserve`, in `For Each` and in a Variant that holds the
  array.

Errors:

- An empty Collection is error 5 for any index. One with items is error 9 for a
  number out of range, 5 for a key it does not have and 13 for `Null`.
- `Err.Raise` turns the HRESULTs of `raised-hresults.txt` into an error of
  Visual Basic, 800Axxxx into the number xxxx, and 0 and any number over 65535
  into error 5, which keeps the description, source and help that Err holds and
  ignores the ones given; 800A0000 raises nothing. Other HRESULTs stay as they are. The file
  was written by `raised-hresults.bas`, which raises the numbers of the ranges
  in its `Main` and lists those that changed. `Err.Number = n` is the same, and
  `Error n` is error 5 for any number outside 1 to 65535.
- `Err.Source` (in brackets in the reference) is the `Name` of the project, also
  for an error of the Dictionary, the FileSystemObject or the RegExp, which name
  no source; ADODB names its class (`ADODB.Recordset`, `ADODB.Field`, ...). An
  error that a class raises with a source keeps it through a late-bound call,
  but not through `CallByName`.
- `Err.Raise` keeps the description and source that Err holds where none is
  given; a run-time error, `Error n` and an error of a server replace them.

The library (lines 757 to 911):

- An object ends with its last reference: the file of a TextStream that was
  never closed is closed then.
- `Fields.Append` works on a Recordset without a connection, and the fields can
  be read before it is opened.
- A bad pattern of the RegExp is error 5020 for a missing `)`, 5019 for a
  missing `]`, 5018 for a quantifier without something to repeat (also after
  `^`, `$`, `\b` and another quantifier), 5021 for a range in the wrong order or
  one that ends in `\d`, and 5017 otherwise (a `)` too many, a `\` at the end,
  `{2,1}`, `(?<`). The first mistake from the left counts.
- Plain text are a `{` that starts no count, a `}`, a `]` by itself or first in
  a set, `\x` and `\u` without their digits, and `\2` without a second group
  (a character by its octal code).
- A search goes on one character after an empty match, so `a??` replaces
  nothing in `aa` three times: `-a-a-`.

Members are looked up when a call runs: a branch that does not run may name
members that the object of the moment does not have (line 844).

WFC (2026-12-17) gives the numbers and texts of `msxml/` and of the 912 lines
here, and the sources of the errors, interpreted and compiled
(`TC-REQ0262-call-by-name-probe-interpret` and `-native`), except the lines of
`known-differences.txt`. These come from the order in which the compiler of
Visual Basic evaluates an expression:

- 403, 594: in `o.Ref(n) & n` the variable is read before the late-bound call
  that changes it. WFC reads it after.
- 575, interpreted only: in `n & c.Ref(n) & n` the first `n` is read after the
  call. WFC reads it before.
- 435: a Variant parameter that stands for an `As Object` variable is written
  straight through, so the error is raised by the assignment in the procedure
  and not, as in WFC, at the end of the call: what follows that assignment does
  not run.

A variable `As C` (a class of the program) that gets a value that is no `C` from
a `ParamArray` ends the program of Visual Basic without a message; that cannot
be recorded.
