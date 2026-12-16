# REQ-0323 — `wfc build` makes an ActiveX DLL

**Content type:** Project requirement

**Status:** Implemented (x64, x86 and ARM64; the limits below)

**Milestone:** MP-0010 — Distribution, Libraries and Command Line

**Source:** The owner's instruction that the WFC compiler compile DLLs;
[ADR-0015](../../architecture/adr-0015-activex-dll.md), and Visual Basic 6
DLLs measured with `evidence/reference/activex-dll`.

**Depends on:** REQ-0295

## Requirement

`wfc build <project.vbp> -o <name>.dll` of a project with `Type=OleDll` shall
write a COM server in a DLL that another program can load and use as it uses
the DLL Visual Basic 6 makes of the project:

- **Classes.** A public class (`VB_Exposed`) has a dual interface `_Class`
  with its public members in Visual Basic's order and with their types, an
  event interface `__Class` when it declares events, and a coclass; public
  enumerations are in the type library, which is a resource of the DLL. A
  class with `Instancing` PublicNotCreatable is in it but cannot be created
  (`CLASS_E_CLASSNOTAVAILABLE`); MultiUse and GlobalMultiUse can. A Private
  class is not in it, but its objects may be handed out `As Object`.
- **Use.** Members are called through the vtable or `IDispatch`, with
  optional and named arguments, `ParamArray`, `ByRef`, arrays, objects and
  default values; `For Each` uses the member with the id -4; an interface of
  `Implements` is reached with `QueryInterface`. `RaiseEvent` calls the
  connected programs, and a `ByRef` argument comes back.
- **Interfaces in a program of WFC.** `Set` to a variable, parameter, array
  element or field declared as a class or interface of a referenced type
  library (`Dim s As IShape`) asks the object for that interface: error 13
  when it lacks it, and the variable keeps what it held. Member calls go to
  the interface, and an `Object` or `Variant` that takes the reference keeps
  it, as in Visual Basic 6. `Is` compares the objects, whichever interfaces
  the variables hold, and `TypeOf` asks for the interface.
- **User-defined types.** A `Public Type` of a public class is a record of
  the type library, with an id of its own, and can be the type of a `ByRef`
  parameter, a result, a property, an array of them and an argument of an
  event. It crosses the vtable as a pointer to the record and `IDispatch` as
  `VT_RECORD` with its `IRecordInfo`; a Variant of a public member holds it
  the same way. A record of another type is `DISP_E_TYPEMISMATCH`. What Visual
  Basic 6 refuses is refused here: a public variable of such a type, a `ByVal`
  or `Optional` one, a private type or one of a standard module in a public
  member, and a fixed-length string in a public type.
- **Life.** `Sub Main` runs once, before the first object; `Class_Initialize`
  and `Class_Terminate` run with the object. `DllCanUnloadNow` says yes when
  no public object is left. Module-level objects end when the DLL is unloaded.
- **Errors.** An error that leaves a member is an `HRESULT`
  `0x800A0000 | number` (a negative number as it is) with its source,
  description and help in the error object or the `EXCEPINFO`; one in
  `Class_Initialize` fails the creation. Endless recursion is error 28. The
  host goes on after each. `End` is a compile error, and a form can only be
  shown modally (error 406 otherwise).
- **Identity.** The ids are derived from the names and the interfaces, so a
  build of the same project has the same ones. `CompatibleMode=` 1 and 2 with
  `CompatibleEXE32=` take the ids, places and member ids of the named DLL (one
  of Visual Basic 6 too), also those of the types whose fields are the same;
  with 2, a member or a type that is gone or changed is a compile error that
  names it.
- **Registration.** `regsvr32 Shop.dll` registers the classes and the type
  library for the machine, `regsvr32 /n /i:user Shop.dll` for the user, and
  `/u` takes them back. `--manifest` writes `Shop.assembly.manifest`, with
  which a program uses the DLL without registration.
- **Linking.** `--link static` puts the runtime in the DLL; `--link dynamic`
  finds `wfcrt.dll` beside the DLL, below `%WFC_HOME%` or in the installation,
  and a host and several DLLs may share it. `--target` picks the architecture,
  which must be that of the host.

A project that cannot be built as a DLL is refused with the reason; the
interpreter is no fallback for a DLL.

## Known limits

- One thread: the program of a DLL runs in the thread that made its first
  object, and a call from another one that COM does not pass on fails with
  `RPC_E_WRONG_THREAD`. The classes are registered without a `ThreadingModel`
  (Visual Basic 6 writes `Apartment`), which makes COM pass them on.
  `ThreadingModel=`, `Unattended=` and `MaxNumberOfThreads=` have no effect.
- After an error in a member a `ByRef` argument of the caller keeps its old
  value; Visual Basic 6 leaves what the member had written until then.
- An array with more than one dimension inside a type is not compiled.
- ActiveX controls (`Type=Control`) and ActiveX EXEs are not built as servers;
  a DLL is not built with Winelib.
- `Sub Main` runs once for each load; Visual Basic 6 runs it again when all
  objects had gone and a new one is made.
- The help context of an error that another program raised without one is 0
  (Visual Basic 6: 1000440).

## Verification

`TC-REQ0323-dll-static` and `-dynamic` (a C++ client; the output agrees with
the one recorded with the DLL of Visual Basic 6), `-limits` (a second thread,
endless recursion), `-manifest`, `-compatible` (the ids of Visual Basic 6's
type library, the types' too), `-registered` (a client compiled by WFC with a
reference to the type library, `WithEvents`, `CreateObject` and the interface
`IShape` of an object, registered for the user and removed; the part about the
interface runs in the interpreter too), `TC-REQ0323-refused-*` (the errors),
and `TC-MP0010-cross-compile` (DLLs for another architecture).
