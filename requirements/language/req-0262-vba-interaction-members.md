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

## Addendum: arguments by reference, and objects as values

- A variable given for a ByRef parameter of a fixed type in a late-bound call
  has to be of that type (error 13 otherwise); a value is converted.
- What a procedure leaves in a ByRef Variant parameter, or in an element of a
  `ParamArray`, goes back to the variable given for it, also to a record field,
  an array element and a `String * n`, converted to its type. An object for a
  variable of a fixed type is error 13; a value for an object variable goes to
  the default member of its object (91 for `Nothing`).
- An object where a value is wanted stands for its default member: 438 when its
  class has none, 450 for a Dictionary or a Collection, 91 for `Nothing` (13
  for a Variant that holds `Nothing` in an arithmetic or logical operation).
- `Err.Raise` and `Err.Number =` turn an HRESULT that stands for an error of
  Visual Basic into that error. An empty Collection is error 5 for any index.
- `Err.Source` is the `Name` of the project (`Project1` without one) unless the
  error names another: the source given to `Err.Raise`, also through a
  late-bound call, or the class of ADODB. Compiled programs carry the name.
- An object of the built-in classes ends with its last reference, also when
  compiled code held it: the file of a TextStream is closed then.
- A bad pattern of the RegExp is error 5017 to 5021 by what is wrong with it.
- A branch that does not run may name members that the object does not have.

Measured: `evidence/reference/call-by-name-probe`; verified by
`TC-REQ0262-call-by-name-probe-interpret`,
`TC-REQ0262-call-by-name-probe-native`, `TC-REQ0323-dll-registered`,
`TC-MP0009-native-95-named-arguments` and
`TC-MP0009-native-98-released-objects`.
