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
  its default value for a Variant and is error 13 for other types, as Null is.
- A Variant given by reference takes a value of any type; a typed variable
  converts it, with error 13 when that fails.

The Dictionary is a server of its own: a wrong call type is 438 there, a value
for its read-only `Count` 450, as is a call with too few arguments. A
Collection has methods only (its `Count` too), and late bound an index that it
does not have is error 5, not 9.

WFC (2026-12-16) gives the numbers and texts of `msxml/` and of the lines here,
interpreted and compiled, except:

- 122, 127: an object for a String variable given by reference (450, not 13),
  and a value for an Object variable that is Nothing (it takes it, not 91).
- 129 to 132, 137, compiled only: a variable of another type for a typed
  parameter by reference is converted, not error 13.
- 140, interpreted only: a variable of a class given by reference is changed.
- 292, 294, 295: a plain late-bound call of a Collection gives error 9 for an
  index that it does not have.
- 308: an HRESULT raised by a member in a plain call keeps its number.
- 348, 350: `"a" & object` without a default value is error 13.
