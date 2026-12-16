# Variables of a COM interface in Visual Basic 6

What `Set`, parameters, arrays, `For Each`, `Is`, `TypeOf` and late-bound
calls do with a reference to an implemented interface (`Dim s As IShape`),
recorded on Windows 11 with Visual Basic 6 SP6.

- `vb6-reference.txt`: the output of `M.bas` with the classes of `library/`
  in one `Type=Exe` project (there they are private classes), compiled with
  `VB6.EXE /make`.
- `P.vbp` runs the same module as a client of the classes in a DLL:
  `wfc build library/PLib.vbp -o PLib.dll`, registered for the user
  (`regsvr32 /n /i:user PLib.dll`). It writes `probe.txt`.

A reference keeps the interface it has when an `Object` or a `Variant` takes
it; only a variable declared with a class or an interface asks the object for
another one.

WFC (2026-12-16) differs from the recording in these lines only:

- `chain var area`, `chain var hello`: a class of WFC that returns a `Variant`
  holding an interface of itself hands out its default interface (the side of
  the DLL).
- `callbyname area`: `CallByName` does not reach the members of COM objects.
- `s kept after 13`: the source of the error is the name of the project.
- `s=5`, `s=empty`: compiled code gives error 424 the general description.
