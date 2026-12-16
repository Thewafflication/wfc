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
- `CallByName` asks for exactly the call type it is given: a property is not
  found as a method. Arguments go by reference. A Let or Set without a value
  is error 446, `Nothing` in place of the object error 5.
- Of an error that the member raises `CallByName` keeps the number only: the
  text is the one of Visual Basic, and a number that is none of its own is
  error 440 "Automation error".

WFC (2026-12-16) gives the numbers and texts of `msxml/`, interpreted and
compiled. It differs on objects of its own (classes of the program, and the
Dictionary that WFC brings): `CallByName` takes a call type less strictly
there and keeps the text of an error the member raised.
