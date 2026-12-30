# REQ-0203 — Class modules foundation

**Status:** Implemented (see `REQ-0204` for the `Me` keyword and the
`Class_Initialize`/`Class_Terminate` lifecycle hooks, `REQ-0205` for
class-typed/`As Object` fields and return types, indexed `Property`
accessors, and unqualified sibling `Property Let` writes, and `REQ-0206`
for `Optional`/`ParamArray`/`Static`/`Public`/`Private` on a class member —
all deferred from this requirement's original Scope and since implemented
as follow-on increments)
**Milestone:** MP-0002 — Core VB/VBA Language Execution
**Depends on:** REQ-0141, REQ-0176, REQ-0197, REQ-0200, REQ-0201, and REQ-0202

## Requirement

The evaluator shall support class modules supplied as separate source texts
alongside the standard module (`wfc::ClassModuleSource{name, source}`; CLI
`wfc [--class <Name> <class source>]... --eval <module source>`), mirroring a
real VB6 project's separate `.cls` files, since this evaluator otherwise
takes one flat, single-module source per run.

A class module's own source declares only these top-level items — no
executable statements, since nothing runs a class module's own body
directly:

```
[Dim|Public] name [As Type]

[Public] Sub Name([[ByVal|ByRef] parameter [As Type]] {, ...})
    statements
End Sub

[Public] Function Name([[ByVal|ByRef] parameter [As Type]] {, ...}) As Type
    statements
End Function

Property Get Name() As Type
    statements
End Property

Property Let Name(parameter [As Type])
    statements
End Property

Property Set Name(parameter As Object)
    statements
End Property
```

- A field declaration (`Dim` or `Public` — see Scope) declares one instance
  field. `Type` is one of the same eight scalar types `Dim` already accepts
  at module level (`Integer`, `Long`, `Double`, `Single`, `Currency`,
  `String`, `Boolean`, `Variant`) minus `Object`; a bare declaration with no
  `As` clause is implicitly `Variant`, matching a bare module-level `Dim`.
  `REQ-0206` later adds `Public`/`Private` visibility, making `Dim` and
  `Public` genuinely distinct (`Dim` becomes an implicitly-`Private`
  synonym, matching real VB6's own default) — every field/method/property
  is reachable via `.` access from outside the class in *this* requirement,
  since visibility is not yet modeled here.
- `Sub`/`Function` methods have exactly the grammar and capabilities
  `REQ-0202` already gives a module-level procedure (`ByVal`/`ByRef`
  parameters, recursion, `Exit Sub`/`Exit Function`), except that a method's
  unqualified name/variable lookups see only its own parameters/locals and
  its *instance's* fields before the names of the standard modules, and
  never another instance's fields.
  Calling a sibling method or `Property Get` of the same class unqualified
  (including a method calling itself, for recursion) is the implicit-`Me`
  equivalent of `Me.Method(...)`; `REQ-0204` later adds an explicit `Me`
  keyword (also covering, for example, passing the current instance itself
  to another call), and `REQ-0205` extends the same unqualified convenience
  to a sibling `Property Let`/`Set` write.
- An unqualified name in a class member's body means, in this order, a local
  variable or parameter, a field, a method or property of the class itself,
  and then what a standard module declares. A procedure (`Private` or
  `Public`) or variable of a standard module with the name of a member of the
  class is therefore passed over in statements, `Call`, expressions and
  assignments. A procedure of a standard module that a class calls does not
  see the names of that class. A constant of the class or of the running
  procedure hides what a standard module declares in the same way, and a
  constant of the procedure also hides a field. A `Property Get`, `Let` or
  `Set` of a standard module, with or without an index, is used in a class as
  in a module; a `Let` and a `Set` of one name are two procedures.
  `Module.Name` means what that module declares, whatever the class or the
  running procedure calls so; in the function `Name` itself it calls that
  function. Compiled code
  refuses an own member used as it cannot be: a value given to a Sub, a
  Function or a Property without a `Let`, or the value of a Property without
  a `Get`.
- The members of an `Enum` of a class are constants of that class: they hide
  what a standard module declares inside the class only, and those of a
  `Private Enum` are not seen outside it. `EnumName.Member` means the member of
  that Enum, whatever the class or the running procedure calls `Member`; an
  Enum of the class comes before one of a standard module with its name.
- A variable declared `As New`, of a class of the project or of a library
  (`StdFont`), gets its object when it is used and holds none, also after
  `Set variable = Nothing`. The same holds for a `Static`, for a field of a
  class or a `Type`, and for each element of an array declared `As New`, also
  after `Erase` or `ReDim`. The declaration decides, not the array: a procedure
  that gets the array as `a() As Item` or in a `Variant`, and `For Each`, see
  `Nothing` in an element that was not used yet. An index is evaluated once
  (VB6 evaluates a function there again for the test and for the object).
- `Cls`, `Locate`, `Color`, `Key` and `Width` are statements of the text screen
  (ADR-0011) only in a program whose standard modules have no Sub or Function
  of that name.
- In the code of a form, an MDIForm or a UserControl its controls and every
  built-in member of that class (`Caption`, `Tag`, `Move`, `Font`) are members
  of the class in this order too: they come before a procedure, variable,
  constant, enumeration member or `Declare` of a standard module.
  `Module.Name` still means the one of the module. A member that only the
  extender has (`Left`, `Visible`, `Move` of a UserControl) or that the class
  lacks (`Cls` of an MDIForm) does not hide the name of a module. `Left` with
  arguments stays the function of the library in a form, also when a module
  has a `Left`.
- `Property Get Name() As Type` returns a value via assignment to its own
  name, exactly like a `Function`; it accepts no parameters (an indexed
  property is deferred — see Scope). `Property Let Name(value [As Type])`
  and `Property Set Name(value As Object)` each accept exactly one
  parameter — the value being assigned — and return nothing. A class cannot
  declare a field and a `Property` accessor under the same name, so
  `obj.Member` unambiguously resolves to a method call (`(` follows), a
  `Property Get` (if the class declares one for that name), or a plain field
  read, in that order.
- `New ClassName` is an expression producing a new instance: every declared
  field is initialized to its type's zero value (matching a `Dim`-declared
  variable's own default). `Dim x As New ClassName` creates that instance on
  the first use of `x`. `Dim x As ClassName` (no `New`) declares a
  variable fixed to that specific class, initialized to `Nothing`, exactly
  like `Dim x As Object` (`REQ-0200`) except `Set`-checked against that one
  class rather than accepting any class's instance.
- `obj.Field`/`obj.Property` reads the field or invokes the `Property Get`;
  `obj.Field = expr` writes the field directly or invokes `Property Let` (a
  `Property Let` of the same name takes precedence over a same-named field —
  moot in practice, since a class cannot declare both); `Set obj.Property =
  expr` invokes `Property Set` when the class declares one, or (`REQ-0205`)
  assigns directly to a class-typed/`As Object` field with no accessor.
  `obj.Method(args)` is an expression
  (`Function` methods) or, via `Call obj.Method(args)`, a statement (`Sub`
  methods), mirroring `REQ-0202`'s existing module-level-procedure
  convention exactly.
- Two `ObjectInstance` values are the same object (`Is`) exactly when they
  were produced by the same `New` (reference identity, not field-by-field
  equality); assigning one to another variable via `Set` shares that same
  identity, so mutating a field through one reference is visible through the
  other. `TypeName` returns the class's own name (its as-supplied spelling);
  `VarType` returns `9` (`vbObject`), matching `Nothing`'s existing result —
  VarType never encodes *which* class, only that the value is an object
  reference. `IsObject` is `True` for a live instance, exactly as it already
  is for `Nothing`.

## Diagnostics

`WFC0126` reports a duplicate or reserved `--class` name. `WFC0127` reports
a class-body line that is not a field, `Sub`, `Function`, or `Property`
declaration. `WFC0128` reports a duplicate or reserved class member name
(a field/method colliding with any existing member, or a `Property`
accessor colliding with an existing field/method — Get/Let/Set of the
*same* property name are meant to coexist). `WFC0129` reports `Property`
not followed by `Get`, `Let`, or `Set`. `WFC0130` reports a `Property Get`
declared with parameters. `WFC0131` reports a `Property Let`/`Set` not
declared with exactly one parameter. `WFC0132` reports a `Property Set`
parameter not declared `As Object`. `WFC0133` reports a `Property` missing
its matching `End Property`. `WFC0134` reports `New`/`As` naming an unknown
class. `WFC0135` reports `.member` naming neither a method, a `Property`
accessor, nor a field. `WFC0136` reports `.member` used on a non-object
expression. `WFC0137` reports `Set` assigning an instance whose class does
not exactly match the target's `As ClassName` declaration (this evaluator
has no class hierarchy, so "match" was always exact identity here;
`REQ-0233` later widened it to also accept an instance of any class that
`Implements` the declared interface).
`WFC0106` (`REQ-0200`'s existing "Invalid use of Nothing") reports member
access on a `Nothing`-valued reference *during actual execution*;
`REQ-0229` later corrected a bug where this fired even for a not-taken
branch's own dry-run parsing, which should never raise a value-dependent
runtime error. Every other diagnostic a class
method/property body can raise reuses the identical module-level-procedure
codes `REQ-0202` already defines (`WFC0072` wrong arity, `WFC0122` a `Sub`
used in an expression, `WFC0123` call-nesting depth, `WFC0016` argument/
assignment type mismatch, `WFC0124`/`WFC0125` misplaced `Exit Sub`/
`Exit Function`).

## Scope

This is a foundation, not a complete VB6 object model. It does not add:

- multiple instances requiring garbage collection semantics beyond ordinary
  C++ `shared_ptr` reference counting — an instance is freed once every
  `Value` holding it is destroyed, with no explicit `Nothing`-assignment
  requirement, unlike VB6's own (also reference-counted) COM object model;
- `CreateObject`, `GetObject`, or any COM/host interop — this evaluator has
  no host to interop with;
- class inheritance, `TypeOf ... Is ...`, late binding, or a default
  member (`obj` used bare implying a default property) — this
  evaluator's class model has no inheritance hierarchy at all;
  `REQ-0233` later added `Implements` interfaces specifically (a
  same-level dispatch contract, not a hierarchy), without changing this.

## Verification

- `tests/evaluator_tests.cpp` covers: a field and a method reading/writing
  it; `New`/`TypeName`/`VarType`/`IsObject` on a live instance; `Property
  Get`/`Let` round-tripping a computed value through a differently-named
  backing field; `Property Set`/`Get` storing and retrieving another class's
  instance through a `Variant` backing field, with `Is` confirming shared
  reference identity after `Set`; a method calling a sibling method of its
  own class unqualified, including self-recursion (`Factorial` calling
  itself from within `DoubleFactorial`, both unqualified); `Nothing`'s
  existing `Is`/class-typed-`Dim` behavior extended to a class-typed
  variable; and diagnostics for member access on `Nothing` (`WFC0106`), an
  unknown class (`WFC0134`), a `Set` class mismatch (`WFC0137`), wrong
  method arity (`WFC0072`), a duplicate class member name (`WFC0128`), a
  parameterized `Property Get` (`WFC0130`), and an unknown member
  (`WFC0135`).
- `TC-MP0002-corpus-337-own-names` (`TC-MP0010-corpus-337-own-names-native`
  in compiled code), `TC-MP0002-corpus-338-own-names-variables` and
  `TC-MP0002-corpus-339-own-names-kinds` (`TC-MP0010-corpus-...-native`)
  verify the order of names against the output of VB6;
  `TC-MP0010-native-module-names` verifies `Module.Name` in both modes, and
  `TC-MP0002-corpus-343-property-values` (also compiled) the properties of a
  module.
- `TC-MP0002-corpus-340-form-names` (`TC-MP0010-corpus-340-form-names-native`
  in compiled code) verifies the same for the built-in members and the controls
  of a form, an MDIForm and a UserControl.
- `TC-MP0002-corpus-344-module-names` and `TC-MP0002-corpus-342-own-enums`
  (`TC-MP0010-corpus-...-native` in compiled code) verify `Module.Name` beside
  local names, properties with an index, `As New StdFont`, a `Sub Cls` and the
  members of Enums against the output of VB6.
- `TC-MP0002-corpus-345-new-again` (`TC-MP0010-corpus-345-new-again-native` in
  compiled code) verifies `As New` for arrays, `Static`, fields and records,
  and when each object is made, against the output of VB6.
- `TC-MP0002-class-cli` verifies a field, a method, `Property Get`/`Let`,
  `New`, `TypeName`/`VarType`/`IsObject`, and `Is` identity through
  `wfc --class ... --eval`.

## Traceability

This requirement implements the class-module layer `REQ-0202`'s own Scope
section named as "the prerequisite the owner's 'finish objects' request
surfaced as missing" and explicitly deferred to "a distinct, separately-
scoped future increment" — chosen next via `AskUserQuestion` from MP-0002's
work-log "Remaining next increments" list, then scoped further via three
more `AskUserQuestion` choices (separate-file classes over an inline
`Class...End Class` block; fields + methods + `Property` accessors over
fields/methods alone; `New`-only over also adding `Class_Initialize`/
`Class_Terminate`).
