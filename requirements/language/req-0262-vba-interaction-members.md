# REQ-0262 — Remaining VBA members reachable without a host UI

## Statement

- **Interaction:** `MsgBox` (function returns `vbOK`; statement form accepted;
  no dialog is shown), `InputBox` (returns the default argument or `""`),
  `Beep`, `DoEvents`; `CreateObject`/`GetObject` raise error 429 (COM
  activation is MP-0003 scope); `SaveSetting`/`GetSetting`/`DeleteSetting`
  use an in-memory store for the life of the run.
- **Conversion/Financial:** `CVDate`, `Rate`, `MIRR`.
- **FileSystem:** `FileAttr`, `FileDateTime`, `GetAttr` (0 or 16),
  `SetAttr`/`ChDrive` (accepted, no effect), `Reset`.

## Scope

Not implemented: `Shell`, `SendKeys`, `AppActivate`,
`GetAllSettings`, `MacScript`, `VarPtr`/`StrPtr`/`ObjPtr`, `IMEStatus`,
the `Calendar` property, and `Width #`. `FileDateTime` is computed from the
file's age against the wall clock. Registry-backed settings persistence is
intentionally not provided.

## Verification

`tests/evaluator_tests.cpp`; `TC-MP0002-vba-members-cli`.

## Addendum (REQ-0263): `CallByName`

`CallByName(obj, name, callType, args...)` (function or statement) calls the
member `name` as `vbMethod` (1), `vbGet` (2), `vbLet` (4) or `vbSet` (8); 3 is a
method or a Property Get, and any other call type is error 438. Variables after
the call type are passed by reference. `Nothing` is error 5.

- A member that is not there, or is `Private` or `Friend`, is error 438. A call
  type that does not fit the member is error 450 for a class of the program and
  438 for a COM object and the classes of the runtime (a Dictionary).
- A Let or Set without a value is error 446, a required argument left out 449,
  one too many 450. Plain late-bound calls (`object.Name(...)`) give the same
  numbers for their arguments.
- An error the member raises keeps its number only: the text is Visual Basic's,
  and an HRESULT that stands for none of its errors is error 440.

Measured: `evidence/reference/call-by-name-probe`; verified by
`TC-REQ0323-dll-registered` and `TC-MP0009-native-95-named-arguments`.
