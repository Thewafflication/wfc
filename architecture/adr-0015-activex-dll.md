# ADR-0015: ActiveX DLLs from `wfc build`

**Content type:** Architecture decision record

**Status:** Accepted; implemented (`REQ-0323`)

**Date:** 2026-12-16

## Context

The owner asked that the WFC compiler compile DLLs. A DLL of Visual Basic 6 is
the ActiveX DLL (`Type=OleDll` in the project): a COM server that runs inside
the program that uses it. [ADR-0004](adr-0004-automation-server.md) named it
as the long-term path for servers, once programs compile to machine code
(MP-0007); they do now. Until now `wfc build` ignored `Type=` and wrote such a
project as an EXE.

How a DLL made by VB6 behaves was measured with two probe projects and a C++
client: its type library, the order of the vtable, the errors, the events,
when `Sub Main` and `Class_Terminate` run, and what it registers.

## Decision

1. **The file** is a DLL with the five functions of a COM server
   (`DllGetClassObject`, `DllCanUnloadNow`, `DllRegisterServer`,
   `DllUnregisterServer`, `DllInstall`), the type library as a resource and
   the program as the payload a built EXE has too. Linked statically it is a
   copy of `wfcrt.dll`; linked dynamically it is a small DLL that loads
   `wfcrt.dll`.
2. **Machine code only.** A DLL has no interpreter fallback: a project the
   native compiler rejects is an error.
3. **The state of a program is one object** (`ProgramState`, a
   `ProgramContext`), not globals. DLLs linked dynamically share the runtime
   library with their host, so every way into a program makes it the current
   one (`ProgramScope`) for the time of the call.
4. **The interface is VB6's:** a dual interface `_Class` per public class with
   the members in VB6's order, an event interface `__Class`, and the enums.
   The type library in the DLL is what the server works from at run time.
   Calls through the vtable reach one dispatcher through a small machine-code
   stub per slot; `IDispatch::Invoke` is `ITypeInfo::Invoke` on the same
   vtable, as in VB6.
   A `Public Type` is a `TKIND_RECORD`, laid out by `ICreateTypeInfo` with
   VB6's alignment (4 bytes on x86, 8 on x64 and ARM64). The program keeps its
   own layout of a record, so each call copies the fields, by the offsets in
   the type library, and copies `ByRef` ones back.
5. **One thread.** The runtime of a program belongs to one thread, so the
   classes are registered without a `ThreadingModel` (VB6 writes
   `Apartment`): COM then creates every object in the host's main apartment.

## Consequences

- A DLL runs inside a host that owns the process: it may not end the process,
  install a crash report or keep the host from exiting.
- `End` is refused in a DLL project, and a form can only be shown modally
  (error 406), both as in VB6.
- The host and the DLL must have the same architecture (`--target`).
- The code of a program linked statically lives in a DLL of its own for the
  debuggers (ADR-0013). Unloading the ActiveX DLL leaves it behind, since a DLL
  must not free another while it goes; loaded again, the ActiveX DLL copies its
  code to fresh memory instead.
- Open: several apartments.

## Addendum: ActiveX controls (2026-12-31, `REQ-0328`)

A project of `Type=Control` is built the same way; its public UserControls get
the OLE interfaces of a control on top (`src/activex/control.cpp`).

1. **A form stands for the container.** The engine knows UserControls on forms
   only. Each control made from outside gets a hidden form without a border
   (`WfcSite_<name>`), so `Extender`, `Ambient`, sizes and focus work as on a
   form of the project. In-place activation makes the window of that form a
   child of the container's window.
2. **The container has the message loop.** The window host is a guest then
   (`UiHost::set_guest`): events of its windows wait in the queue as always,
   one posted message has them run, and nothing looks into the message queue
   of the thread.
3. **An error nobody handles does not end the container.** Visual Basic 6 ends
   the process; a control of WFC says what happened and stays quiet.

## References

- [ADR-0004](adr-0004-automation-server.md)
- [REQ-0323](../requirements/language/req-0323-activex-dll.md)
- [ADR-0008](adr-0008-native-compilation-pipeline.md)
