# ADR-0013: Debugging Visual Basic Programs

**Content type:** Architecture decision record

**Status:** Accepted by the owner (2026-11-30); phase 1 (interpreter)
done; phase 2 (native PDB):
lines, procedures, locals, types and module variables done (x64, x86,
ARM64)

**Date:** 2026-11-30

## Context

WFC runs a project two ways: natively (`wfc run`, `wfc build`; ADR-0008) and
through the interpreter (`--interpret`). Neither can be debugged today. The
VB6 IDE gave programmers breakpoints, stepping, the call stack, the Locals and
Watch windows, the Immediate window, `Stop`, `Debug.Assert` and break on error;
WFC users have only `Debug.Print`.

What the two engines offer a debugger:

- **The interpreter** reads source text and executes while it parses
  (ADR-0008, Context). Every statement, at module level, in a procedure body,
  inside a block, an error handler or a `GoSub` routine, passes through
  `Interpreter::parse_statement` (`src/interpreter/statements.cpp`); a
  statement that is only being skipped runs with `execute_` false. Positions
  are byte offsets into the text of the running module (`source_`, swapped
  for a class or form module's text while one of its members runs).
  `attach_position` (`src/evaluator.cpp`) already maps an offset to a module
  and a 1-based line, counting back the line breaks that joining ` _`
  continuations removed, and `main.cpp` maps a line of the concatenated
  standard modules back to its `.bas` file (`Project::module_spans`). A call
  pushes a `Scope` on `scopes_` (`invoke_definition`, `calls.cpp`) and sets
  `current_procedure_def_`; a `Scope` holds the frame's variables with their
  declared kinds (Variant, object, fixed string, constants, statics). Program
  output collects in `output_` and is written when the run ends.
- **Native programs** are compiled by `wfc_compiler` (AST, IR, one back end per
  architecture). `wfc build` writes the runtime image with the generated code
  appended as a payload (`src/package.cpp`); at start-up the loader copies the
  code into `VirtualAlloc` memory and patches its entry table
  (`src/compiler/native_host.cpp`). That code belongs to no PE module, so a
  debugger has nothing to attach a PDB to.
- `cdb`/WinDbg is not installed on the development machine (the Windows Kits
  `Debuggers` folder holds only `dbghelp`/`dbgcore`).

## Decision Drivers

- Debug in an editor people already use (VS Code) and also from a terminal.
- Scripted, deterministic tests with no window or editor.
- No second interpreter: the debugger observes the existing one and changes
  nothing when no debugger is attached (the corpus and the native oracle tests
  must not slow down or change).
- VB6's own debugging vocabulary: `Stop`, `Debug.Assert`, break on unhandled
  errors, Locals with VB6 types.
- Native programs debuggable with the platform's own tools (Visual Studio,
  WinDbg, cdb) through a PDB, without a toolchain on the user's machine.

## Considered Options

Front end (owner's choice, 2026-11-30: **both 1 and 2**):

1. **A Debug Adapter Protocol (DAP) server.** One JSON protocol that VS Code,
   Visual Studio and other editors speak; requests map one to one onto the
   features above; tests drive it with JSON over stdio.
2. **A terminal command debugger** in the style of gdb/cdb
   (owner's choice of syntax, 2026-11-30: gdb-style, not VB6 IDE names).
3. A VB6-IDE-like GUI. Rejected: a large UI of its own for what editors give
   through DAP.

Native debug information:

1. **CodeView in a PDB, the code in a real PE section** (recommended, phase 2).
2. Keep the code in `VirtualAlloc` memory and teach only the WFC debugger
   about it (a private line table). Rejected as the only answer: Visual
   Studio, WinDbg and cdb could not use it.
3. DWARF. Rejected: Windows debuggers read CodeView/PDB.

## Decision

### 1. One debugger core, two front ends

A debugger core (`src/debugger/`, library `wfc_debugger`) owns breakpoints,
the stepping state and the stop/resume handshake. It talks to the
interpreter through a small hook interface and to the front ends through
events (`stopped`, `output`, `exited`) and requests (set breakpoints,
continue, step, stack, scopes, variables, evaluate). It does not depend on DAP
or on the terminal.

- `wfc debug <project.vbp | file.bas ...> [run options]` starts the terminal
  debugger on the interpreter (`--interpret` is implied in phase 1).
- `wfc debug --dap <project...>` serves DAP over stdin/stdout; the program's
  `Print` output and `Debug.Print` go out as DAP `output` events
  (`stdout`/`console` categories), never on stdout itself. Over
  TCP it is served by `wfc debug --listen` (ADR-0017).
- A minimal VS Code extension (`tools/vscode-wfc/`: `package.json` declaring
  debug type `wfc` and the `wfc debug --dap` executable) makes F5 work. It is
  not needed by the tests.

### 2. The interpreter hook

- `Interpreter` gets a nullable `DebugHook*` (null when not debugging, so the
  normal path costs one pointer test per statement). `parse_statement` calls
  `hook->statement(offset)` before each statement that will execute
  (`execute_` true), after the ON KEY check. The call identifies the module
  (main text or a class/form module by name) and the offset; the core turns it
  into file and line through a per-module line-start table built once, using
  the same continuation and module-span mapping as error positions.
- Only the first statement on a line stops for a line breakpoint or a step,
  as in VB6 (a line with `a = 1: b = 2` stops once). A single-line `If`'s
  branch statement does not stop on its own.
- While stopped, the hook blocks the interpreter thread. The front end runs on
  its own thread (it reads stdin) and hands requests to the interpreter thread
  through a queue, so variable reads and evaluations run on the interpreter's
  thread with its state intact. A form program's host keeps pumping its
  message loop while it waits, so windows repaint (the Win32 and text hosts
  get a `wait_while_stopped` service; console programs come first, form
  programs after them — owner's choice of order).
- Frames: the core keeps its own frame list, pushed and popped by
  `invoke_definition` (procedure name, class or form instance, the module,
  the call-site offset). Frame 0 is the module-level code (or the event loop
  for a form program). The `scopes_` index of each frame gives its locals.

### 3. Features

| Feature | Behaviour |
| --- | --- |
| Line breakpoints | `file:line`; a line with no statement moves to the next statement line in the same procedure, as VS Code expects (`verified` with the actual line) |
| Conditional breakpoints | A VB expression evaluated in the frame at the line; stop when it is True. Hit counts (`= n`, `>= n`, `% n`) as DAP defines them |
| Function breakpoints | `Module.Proc` or `Class.Member`: stop at the first statement of the body |
| Logpoints | DAP `logMessage` with `{expr}` interpolation, written as output |
| Stepping | step into (next statement anywhere), over (next statement at this frame depth or shallower), out (next statement after the current frame returns); a step that ends the program reports `exited` |
| Pause | sets a flag the next statement hook honours |
| Call stack | procedure name with its module (`Form1.Command1_Click`, `Module1.Main`), file, line |
| Scopes | Locals (parameters, `Dim`s, the Function's return slot, `Me`), Statics, Module (module-level variables of the frame's module), Globals (`Public` of other modules) |
| Values | As VB6's Locals window shows them: `Integer`, `Long`, `Single`, `Double`, `Currency`, `Date` (`#1/2/2026#`), `String` (quoted), `Boolean`, `Byte`, `Decimal`; Variant shows its subtype (`Variant/Long`); `Empty`, `Null`, `Nothing`; arrays expand by index with their bounds (`Long(1 To 10)`); UDTs expand by field; class instances expand by field and show the class name; COM objects show their type name (no property reads: a Get can have side effects) |
| Watches / evaluate | An expression evaluated by the interpreter's own expression parser in the selected frame, as the Immediate window does; `?expr` in the terminal; assignments (`x = 5`) and `Set` allowed in the `repl` context only. A frame other than the top one is evaluated by temporarily making its scope current |
| Set variable | DAP `setVariable` for a scalar or Variant local, by an assignment statement in that frame |
| `Stop` | Stops like a breakpoint when debugging (reason `pause`/"Stop statement"); without a debugger it keeps ending the program, as today |
| `Debug.Assert` | A False assertion stops (reason `exception`, "Debug.Assert") when debugging; ignored otherwise, as a compiled VB6 program does |
| Break on error | DAP exception filters: **unhandled errors** (on by default, VB6's default) stop at the failing statement with the error number and text before the run ends; **all errors** also stops where `On Error` would handle it. The frames are still alive at that stop |
| Output | Delivered while the program runs (before the next statement, and when a procedure ends), always before a `stopped` event |

### 4. Terminal syntax (gdb-style)

`run`/`r`, `continue`/`c`, `next`/`n`, `step`/`s`, `finish`, `break`/`b`
`file:line | line | Proc [if expr]`, `tbreak`, `delete [n]`, `disable n`,
`enable n`, `info break`, `backtrace`/`bt`, `frame n`/`up`/`down`,
`print`/`p expr` (also `? expr`), `whatis expr`, `set var statement`,
`info locals`, `info globals`, `display expr` (shown at every stop),
`undisplay`, `watch expr` (stops when the value changes, as gdb's
watchpoints do; deleted when its procedure returns), `list`/`l`,
`catch error all|unhandled|none`, `quit`/`q`. Commands come from stdin, so
a test pipes a script in and compares the transcript.

### 5. Native programs (phase 2)

1. **The generated code lives in a DLL of its own** (revised in phase 2,
   step 3; first planned as a `.wfc` section of the runtime image). The
   runtime is built with Control Flow Guard, so code in a new section of
   the runtime image would not be a valid target of the runtime's
   indirect calls into the program (its entry, class methods, event
   handlers), and its exception directory would have to be merged with
   the runtime's. `wfc build` (x64) instead writes the image as a small
   DLL, `__wfc_code.dll`, with one read/write/execute section holding the
   image unchanged, its own exception directory and a debug directory for
   the PDB; it is not built with Control Flow Guard, so all of it is a
   valid call target. The program carries it in its payload (`--native-code
   @__wfc_code.dll`); the loader maps it with `LoadLibraryEx`, checks that
   it holds the image, and fills the entry table in place. The relative
   addressing of the image (ADR-0008) is unchanged and nothing is
   relocated. The program is still one file; debuggers see the code as the
   module `__wfc_code.dll`.
2. **The compiler emits CodeView into a PDB** written by WFC itself (MSF
   container, PDB/TPI/IPI/DBI streams, a module stream with `S_GPROC32`,
   `S_REGREL32` locals and `DEBUG_S_LINES` line tables against the source
   files, a section map and publics). The back ends record, per IR
   instruction, the source line it came from and the code offset it starts
   at; lowering records each local's frame slot and type. VB types map to
   CodeView types: `Integer` `T_SHORT`, `Long` `T_LONG`, `Single`/`Double`
   `T_REAL32`/`T_REAL64`, `Boolean` `T_SHORT`, `Byte` `T_UCHAR`, `Currency` a
   64-bit integer named `Currency`, `String` a `BSTR`-like pointer to
   `wchar_t`, Variant a 16-byte structure, objects and arrays opaque
   pointers, UDTs `LF_STRUCTURE`s with their fields.
3. The code DLL's debug directory has an `RSDS` entry naming the PDB with
   its GUID and age, so Visual Studio, WinDbg and cdb load it as usual.
   `wfc build --pdb` writes `PROGRAM.pdb` beside the program (x64); without
   it no PDB is written.
4. Checked with dbghelp (the library of WinDbg and cdb) in the tests and
   with DIA (what Visual Studio reads) by hand; cdb is not installed here.
5. `wfc debug --native` drives native programs too (owner, 2026-12-02,
   reversing the "not now" of 2026-12-01): in this process, with the debug
   information the compiler made, so no PDB is needed for it; the PDB
   stays for Visual Studio, WinDbg and cdb.

## Consequences

- One pointer test per statement when not debugging; nothing else changes on
  the normal path.
- The interpreter is the debuggable engine first. A program that behaves
  differently natively is debugged natively only after phase 2.
- Breakpoints inside built-in classes written in VB (`Collection`,
  `Scripting.Dictionary`; `builtin_class_sources.hpp`) are not offered; step
  into steps over them.
- Evaluating watches runs user code (Property Get, functions) as VB6 does;
  a watch can change state.
- The PDB writer is WFC's own code to keep and to test; no Microsoft linker or
  DIA SDK is needed at build or run time.
- Moving native code into a PE section touches packaging for all three
  architectures; x86 and ARM64 are checked by GitHub Actions only.

## Implementation Order

Phase 1, the interpreter:

1. The debugger core and the statement hook; `wfc debug` terminal mode with
   `break file:line`, `run`, `continue`, `next`, `step`, `finish`, `bt`,
   `print`, `quit`; scripted tests for console programs.
2. Locals, statics, module scopes with VB6 type rendering (Variant subtypes,
   arrays, UDTs, objects); `set var`; watches.
3. Conditional and function breakpoints, hit counts, `Stop`, `Debug.Assert`,
   break on error.
4. The DAP server (`--dap`) over the same core; tests that send DAP JSON
   (initialize, setBreakpoints, launch, configurationDone, threads,
   stackTrace, scopes, variables, evaluate, next/stepIn/stepOut, continue,
   disconnect) and check the responses and events.
5. Form programs: stopping inside event handlers with the headless, Win32 and
   text hosts.
6. The VS Code extension.

Phase 2, native: the `.wfc` section, line tables, the PDB writer, locals and
types, then the owner's decision on driving native exes from `wfc debug`.

## What Is Built

This section lists each landed step and what is left.

- **Phase 1, step 1 (2026-11-30).** `wfc debug <project | file.bas>` runs the
  interpreter under the terminal debugger. The interpreter calls a
  `DebugHook` (`src/interpreter/debug_hook.hpp`) before each executed
  statement and around each procedure body; `wfc::debugger::Session`
  (`src/debugger/session.cpp`) keeps the modules' line tables, the frames
  and the breakpoints and decides when to stop; `Terminal`
  (`src/debugger/terminal.cpp`) reads the gdb-style commands `break`,
  `tbreak`, `delete`, `info break`, `run`, `continue`, `next`, `step`,
  `finish`, `backtrace`, `print`/`?` and `quit` from stdin.
  `Interpreter::debug_evaluate` evaluates an expression in the current
  frame and restores the position and Err. Frames are named
  `Module.Proc` (`Attribute VB_Name`, else the file name) and
  `Class.Member`; `Dim`, `Const` and `Static` lines and statements after
  the first on a line do not stop. Tests: `tests/debugger/NN-name.bas|vbp`
  with a `.gdb` command script and the `.expected` transcript
  (`TC-ADR0013-debugger-*`).
  (`Next`/`Loop`/`Wend` lines stop since phase 1, step 8.)
- **Phase 1, step 2 (2026-11-30).** `frame`, `up`, `down` select a frame;
  `print`, `whatis`, `set var`, `display` and `watch` work in the selected
  frame. The hook's `enter` passes a `DebugFrame` (scope index, instance
  depth, procedure); the interpreter evaluates in an outer frame by making
  `current_scope()` return that frame's scope while `scopes_` has the size it
  had at the stop (a call the expression makes pushes its own scope as
  usual) and by setting the deeper instances aside; scopes are never moved,
  since suspended C++ frames hold references to them. `info locals` lists
  the frame's variables in the order they are first written in the
  procedure (parameters first) plus `Me`; `info globals` the module-level
  variables with their types. Values show VB6 types: `Variant/Integer`,
  `String * 4`, `Long(1 To 3)`, a UDT as `{X = 3, Y = 4}`, a class instance
  as `Counter {mTotal = 12}` (three levels deep), controls and COM objects
  as `<Type>`. Watchpoints are evaluated at each line's first statement and
  report the old and new value at the statement after the change. Test:
  `tests/debugger/03-inspect`.
- **Phase 1, step 3 (2026-11-30).** `break [FILE:]LINE | PROC [if EXPR]`
  (a procedure breakpoint, `Proc`, `Module.Proc` or `Class.Member`, stops
  at the first statement of each call), `condition`, `ignore`, `enable`,
  `disable`; a condition is evaluated as `CBool(expr)` in the frame, and
  one that fails stops with the reason. `Stop` breaks under the debugger
  (the hook's `break_here`) and ends the program without one, as before;
  `Debug.Assert` evaluates its condition under the debugger only and breaks
  when it is False. Run-time errors break at the innermost failing
  statement, before the run ends, with the frames alive: `catch error
  unhandled` (default, VB6's "Break on Unhandled Errors": no active
  procedure has an `On Error`), `all`, `none`. Tests:
  `tests/debugger/04-breaks`; `02-class-error` now stops at its unhandled
  error.
- **Phase 1, step 4 (2026-11-30).** `wfc debug --dap` serves DAP on
  stdin/stdout (`src/debugger/dap.cpp`, with a small JSON value of its own,
  `json.cpp`). The program comes with the `launch` request (`program`,
  `stopOnEntry`). Requests: initialize, launch, setBreakpoints (conditions,
  hit conditions, logpoints), setFunctionBreakpoints,
  setExceptionBreakpoints (`all`, `unhandled`), configurationDone, threads,
  stackTrace, scopes (Locals, Module), variables (UDT fields, class fields
  and array elements expand), evaluate (in the `repl` context `x = 5` runs
  as in the Immediate window and `?expr` prints), setVariable, continue,
  next, stepIn, stepOut, pause, disconnect, terminate. Events: initialized,
  stopped (`entry`, `step`, `breakpoint`, `function breakpoint`, `pause`,
  also for `Stop`, `exception` for errors and assertions, `data
  breakpoint`), output (`stdout` for `Print`, `console` for `Debug.Print`
  and logpoints, `stderr` for the error that ended the run), exited,
  terminated. A reader thread queues requests; all debugger state changes
  on the interpreter thread. While the program runs only pause,
  set*Breakpoints, threads, disconnect and terminate are taken (at the next
  line), so a scripted session is deterministic. Declarations (`Option`,
  `Type`, `Public`, procedure headers, ...) never stop, nor does the `Call
  Main` a project adds after its modules. Tests:
  `tests/debugger/NN-name.dap`, one request per line; the runner frames
  them, writes `<dir>` for the case folder and compares (`-DUPDATE=1`
  rewrites the expected file).
- **Phase 1, steps 5 and 6 (2026-11-30).** Form programs: event handlers
  run through `invoke_definition`, so breakpoints, stepping, the stack and
  `Me`/control properties work in them with no change; stepping past the
  end of a handler stops in the next handler the event loop runs. Test:
  `tests/debugger/07-form-events` (the headless host, scripted clicks and
  typing). The VS Code extension is `tools/vscode-wfc` (plain JavaScript,
  no build step): debug type `wfc`, F5 on a `.bas`/`.vbp`, `wfc.path`.
  (Forms repaint at a stop since phase 1, step 7.)
- **Phase 2, step 1 (2026-11-30).** Line tables. Each IR instruction carries
  the line of the statement it came from (a statement nested in a block
  keeps its own line; the block's own code gets the block's), and each IR
  function its module (the class or form; empty for the standard modules),
  its spelling and its header line. The x64 back end records, for every
  function, its code range in the image and the code offset where each line
  starts (`NativeImage::functions`; in memory only, not in the image file).
  The machine code is unchanged. Test: `wfc_debug_info_tests`
  (`TC-ADR0013-debug-info`).
- **Phase 2, step 2 (2026-11-30).** Unwind data. The x64 back end appends
  an UNWIND_INFO per function (the prologue `push rbp; mov rbp, rsp; sub
  rsp, frame` with RBP as the frame register) and a RUNTIME_FUNCTION table
  to the image; the image file (version 2) says where the table lies, and
  the loader registers it with `RtlAddFunctionTable`, so stack walks,
  debuggers and exceptions pass through generated frames. The test unwinds
  a frame of a generated function with `RtlVirtualUnwind`. Left for phase 2:
  the code in a PE section of the built program (whose exception directory
  must then hold these entries, since a dynamic table does not apply to
  addresses inside a loaded image), the PDB writer, locals and types; the
  x86 and ARM64 back ends record no lines or unwind data yet.
- **Phase 2, step 3 (2026-12-01).** The code DLL (decision 5.1 as
  revised): `src/compiler/code_dll.cpp` writes it, `wfc build` carries it
  for x64 programs, and `run_native_image` runs the code where Windows maps
  it. Test: `wfc_debug_info_tests` loads such a DLL, finds the image at its
  place and a generated function through the module's own exception
  directory.
- **Phase 2, step 4 (2026-12-01).** The PDB. `src/compiler/pdb_writer.cpp`
  writes an MSF 7.00 file: the PDB info stream (GUID, age, `/names`), empty
  TPI and IPI, the DBI stream (a module `wfc` and a `* Linker *` module with
  the section's `S_SECTION`, one section contribution, the section map, the
  source files, the section header), the `/names` string table, global
  (`S_PROCREF`) and public (`S_PUB32`) symbols with their hash tables, and
  the module stream: `S_OBJNAME`, `S_COMPILE3`, an `S_GPROC32`/`S_END` per
  procedure (`Proc`, or `Class.Member` for a class or form), then the C13
  file checksums and line tables. Lines map to the project's files through
  its module spans and class files. `wfc build --pdb` writes it and names it
  in the code DLL. A pitfall found on the way: the section map's last,
  absolute entry must have frame 0 (as MSVC writes it); with another frame
  DIA takes it for a section covering every address and every lookup by
  RVA fails (dbghelp then failed at random). Tests:
  `wfc_debug_info_tests` loads a DLL and its PDB with dbghelp, maps every
  line-table address back to its line and finds procedures by name;
  `TC-ADR0013-build-pdb` builds a program with `--pdb`.
- **Phase 2, step 5 (2026-12-01).** Locals. Lowering records each
  procedure's variables (name, slot, CodeView type) and the x64 back end
  their offsets from RBP; the PDB has an `S_REGREL32` for each inside its
  procedure. The test lists a procedure's locals with dbghelp at an
  address inside it. Names are in lower case (the compiler keeps no
  spelling for them).
- **Phase 2, step 6 (2026-12-01).** Types and module variables. The TPI
  stream (with its hash stream; without it dbghelp crashes on a TPI that
  has records) describes: `VBString { int refs; int length; char
  text[260]; }`, the block a String handle points to, so a String shows its
  text; an `LF_STRUCTURE` per UDT with its fields (nested UDTs, Strings,
  fixed arrays inside a record as `LF_ARRAY`); 64-bit `LF_POINTER`s for
  ByRef parameters. Built-in types: Boolean and Integer `T_SHORT`, Byte
  `T_UCHAR`, Long `T_INT4`, Single and Double `T_REAL64` (the compiler keeps
  a Single as a rounded double; step 5 had wrongly said `T_REAL32`); a
  Variant, object or array is its handle (`T_64PVOID`). Module-level
  variables are `S_GDATA32` records at their place in the image, in the
  global symbol hash. Tests: `wfc_debug_info_tests` reads a UDT local's
  type (name, size, fields), a String local's pointee (`VBString`), a ByRef
  UDT parameter and module variables with dbghelp.
- **Phase 2, step 7 (2026-12-02).** Names as written, objects and Variants.
  The parser keeps each declaration's, parameter's, UDT's and field's
  spelling, so locals, module variables, results, UDTs and fields have
  their written names in the PDB. An object of a class the program
  declares points to a structure named after the class: the runtime's
  24-byte header, then the fields at their offsets; classes are first
  declared as forward references, so a field may hold its own class. A
  generic `Object`, a form or a control stays a handle. A Variant points
  to `VBVariant`, the runtime's box `{ refs; Value }`: the PDB writer
  measures where this build's `std::variant` keeps its alternative index
  (by comparing two values that differ only in it) and describes it as
  `kind` (an enum of the alternatives: Long, String, Boolean, ...),
  overlaid by the scalar alternatives at the value's place, and, where
  `std::string` has the MSVC release layout, its short text. Tests read a
  class object's structure and a Variant's box with dbghelp.
- **Phase 2, step 8 (2026-12-02).** x86 and ARM64. Both back ends record
  line tables, locals (x86: from EBP; ARM64: from x29), module variables
  and the type descriptions as x64 does. The code DLL is PE32 for x86 (no
  exception directory: x86 unwinds by the EBP chain) and PE32+ for ARM64
  with its exception directory; programs built for any of the three run
  from it. ARM64 gets unwind data: the frame record now sits 16-byte
  aligned at the top of the frame (the frame's size does not change), so
  each function's `.xdata` describes it as the canonical prologue would
  (`alloc`, `set_fp`, `save_fplr_x`), and the loader registers the `.pdata`
  table as on x64. The PDB writer takes the target's machine numbers,
  frame register (EBP 22, x29 79, RBP 334) and pointer size (32-bit near
  pointers on x86); the Variant box is described only when the target is
  the architecture of the WFC that writes the PDB (its layout is measured
  in that build). Tests (run on x64): dbghelp reads x86 and ARM64 DLLs and
  PDBs from their files (lines, frame-relative locals, a String's pointer
  size); the ARM64 unwind records are decoded and checked against the
  frames; `TC-ADR0013-build-pdb` now runs on every architecture in GitHub
  Actions. Not checked here: running x86 and ARM64 code from the DLL and
  unwinding ARM64 frames, which only the GitHub Actions runners do.
  Correction (2026-12-02/03): the x86 builds broke in CI from this step
  on, so the x86 code DLL first ran there later, and then failed (the
  mapped code differed from the image, or the process faulted). x86
  programs ran from memory for a day while a CI probe (with the code DLL
  forced, a byte-exact mismatch report and an x86 crash stack) built and
  ran static and dynamically linked programs from the DLL in the x86
  Debug and Release jobs: all ran. The original cause was not pinned
  down; the check now skips the entry table at the architecture's
  pointer size (it skipped eight bytes an entry). x86 programs run from
  their DLL again and the probe is gone; should the mismatch come back,
  its message names the first differing byte and where the DLL lies.
- **Phase 1, step 7 (2026-12-02).** Forms repaint at a stop. `UiHost`
  has `repaint()`: the Win32 host dispatches only `WM_PAINT` (each window
  paints from its persistent surface and the controls draw themselves; no
  VB code runs, and clicks and keys stay queued until the program goes on),
  as VB6's break mode leaves the forms drawn but deaf. While stopped, the
  terminal reads the command on a thread and the DAP server waits for
  requests in 50 ms steps, calling `repaint()` in between. Text-mode forms
  need nothing: the console keeps its contents. Test: the Win32 host test
  paints an invalidated form with `repaint()` and finds a posted key still
  queued.
- **Phase 1, step 8 (2026-12-02).** The `Next`, `Loop` or `Wend` that
  closes a running loop is reported to the debugger as a statement of its
  own (`Interpreter::debug_loop_end`), so stepping stops on it at every
  pass and a breakpoint can be set on it, as in VB6. The transcripts of
  `01-break-step` (finish returns to `Next i`) and `03-inspect` (the
  watchpoint reports the change at `Next k`) changed accordingly.
- **Owner's decision (2026-12-01):** `wfc debug` does not drive native
  programs for now. Native programs are debugged with Visual Studio,
  WinDbg or cdb and the PDB of `wfc build --pdb`; `wfc debug` stays on the
  interpreter.
- **Owner's decision (2026-12-02):** `wfc debug` also debugs native
  programs ("do native debugging now too").
- **Native, step 1 (2026-12-02).** `wfc debug --native` (x64). The front
  ends now inspect a `Target` (`src/debugger/target.hpp`): the interpreter
  is one (`InterpreterTarget`), the native runner another, so the same
  terminal commands work on both. `NativeDebugger`
  (`src/debugger/native.cpp`) compiles nothing itself: `wfc debug
  --native` compiles the program in memory, as `wfc run` does, and runs it
  in this process with the debugger attached (`NativeDebugHook` of
  `run_native_image`). Breakpoints are int3 bytes at the line starts of the
  line tables, caught by a vectored exception handler; the breakpoint's
  byte is put back, the session decides (the same `Session::consider` as
  for the interpreter: breakpoints, conditions, hit counts, logpoints,
  stepping by frame depth, watchpoints), then the trap flag steps past the
  instruction and the int3 goes back. While stepping or watching every line
  start is armed. The stack is walked with `RtlVirtualUnwind` (the unwind
  data of the generated code and of the runtime), so calls made through the
  runtime (class methods, events) are frames too. Values are read from the
  frames the compiler described (RBP offsets, types): scalars, Strings,
  Variants (the box's Value, shown by the interpreter's display), UDTs,
  class objects (and `Me` and its fields in a method), fixed and runtime
  arrays; a path (`p.X`, `c.Items`) is read directly, and any other
  expression is evaluated by a helper interpreter (with Option Explicit)
  over the frame's values. `set var` sets numeric variables. Run-time
  errors break at the failing line (`catch error`: an error is handled when
  a procedure on the stack has `On Error`). Tests:
  `tests/debugger/NN-name.native.gdb` (01, 02, 03: the interpreter's
  scripts on the compiled program). (The differences from the interpreter
  this step had are gone: steps 6 and 7.)
- **Native, step 2 (2026-12-02).** Native programs over DAP: a launch
  request with `"native": true` (the VS Code extension's `native` option).
  The protocol keeps its own stream on stdout; while the program runs
  `std::cout` goes to a buffer that sends `stdout` output events. Native
  code reaches the session only at armed lines, so a `pause` or a change of
  breakpoints that arrives while it runs arms every line start from the
  reader thread (`NativeDebugger::interrupt`, which does nothing while the
  program is stopped: the lock is held then); the next line then takes the
  request. `set var` (and `setVariable`) also sets a numeric field
  (`p.Y`). Test: `tests/debugger/08-dap-native.dap` (05's requests on the
  compiled program).
- **Native, step 3 (2026-12-02).** `Stop` and `Debug.Assert` in native
  code. `Stop` compiles to the `stop_statement` service and a False
  `Debug.Assert` condition to `assertion_failed` (entries 123 and 124 of
  the entry table). Under the debugger both break with the interpreter's
  messages; without one `Stop` ends the program, as the interpreter does,
  and a failed assertion does nothing. Test:
  `tests/debugger/04-breaks.native.gdb`.
- **Native, step 4 (2026-12-02).** Native debugging of x86 and ARM64
  programs, in a wfc of that architecture. Breakpoints are `int3` on x86
  and `brk #0xF000` (four bytes) on ARM64. x86 steps past a breakpoint
  with the trap flag, as x64 does; ARM64 has none in user mode, so after
  a breakpoint that stays the debugger arms every other line start, and
  the first one the program reaches puts the breakpoint back (a loop on
  one line that reaches no other line start runs on without it). ARM64
  walks the stack with the system unwinder over the code's `.xdata`, as
  x64 does. x86 has no unwind data: in generated code the walk follows
  the EBP chain; past runtime code (an error raised in a service, a
  procedure called back from the runtime) it finds the next return
  address into generated code on the stack (after a `call rel32` or
  `call [ebx + n]`) and that frame's EBP from the call's `add esp, n` and
  the prologue's frame size. The native test cases (`*.native.gdb`,
  `08-dap-native`) run on every Windows architecture; x86 and ARM64 are
  checked in CI only.
- **Native, step 5 (2026-12-02).** Loop lines as the interpreter has
  them. The compiler now lays out every loop with its test at both ends:
  the opening line tests once, and the closing line (`Next`, `Loop`,
  `Wend`, kept on the statement as `end_at`) steps, tests again and goes
  back into the body. That code carries the closing line, so stepping
  through a compiled loop visits `For`, the body, `Next`, the body,
  `Next`, as in the interpreter; a `Do` that tests nothing has one
  instruction of its own line, so it stops there too. The rotated loop
  also takes one branch less per round.
- **Native, step 6 (2026-12-03).** Native inspection reads as the
  interpreter's. Locals are listed as the interpreter lists them (a
  Function's result, then parameters and locals in declaration order:
  their slots) and globals in declaration order (their offsets); a
  fixed-length String is `String * n` (the length is on the debug type);
  an array's type shows its bounds, `String(1 To 3)`, read from the array
  block when it is allocated; and `set var` on a name the program does not
  have gives the evaluator's `WFC0015: undeclared variable`.
  `03-inspect.native.expected` is now the interpreter's transcript.
- **Native, step 7 (2026-12-03).** `set var` on a String in native code
  (a fixed-length one is padded or cut), and numbers converted as an
  assignment converts them: the evaluator runs `CInt`, `CByte`, `CLng`,
  `CDbl` or `CStr` over the expression, so a native `set var` rounds as
  VB does and fails with the interpreter's overflow error. The new String
  is made and the old one released by the native host
  (`debug_assign_string`). Variants, objects and whole UDTs are still not
  set in native code.
- **Native, step 8 (2027-01-01).** Native debugging on Linux without Wine
  (ADR-0016), x64 and ARM64. A handler of `SIGTRAP` takes the place of the
  vectored exception handler. The session runs inside it, which is safe
  because breakpoints lie in generated code only: the thread is then in no
  function of the C library and holds no lock. x64 steps past a breakpoint
  with the trap flag in the saved registers, ARM64 by the other line starts,
  as on Windows. The image's unwind data is that of Windows, so the debugger
  gives libgcc's unwinder one DWARF entry for the whole image
  (`__register_frame`): at every line start the caller's frame pointer lies
  at the frame pointer and the return address above it, in the code of both
  processors. `_Unwind_Backtrace` then goes through the signal frame, the
  runtime and the generated code alike. Programs that are not debugged get
  neither. The Winelib build refuses `--native` with the reason.

## References

- ADR-0005 (UI hosts), ADR-0008 (native compilation pipeline), ADR-0009
  (Variants, objects and forms in native programs).
- Debug Adapter Protocol specification, microsoft.github.io/debug-adapter-protocol.
- Microsoft PDB format (github.com/microsoft/microsoft-pdb) and the LLVM PDB
  documentation (llvm.org/docs/PDB).
