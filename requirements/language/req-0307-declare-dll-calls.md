# REQ-0307 — Calling `Declare`d DLL routines

**Content type:** Project requirement

**Status:** Implemented

## Statement

- **Signature.** The `Lib`, `Alias` and parameter list of a `Declare` line are
  kept: for each parameter `ByVal` or `ByRef` and its type (`Long`, `Integer`,
  `Byte`, `Boolean`, `String`, a user-defined type) and the result type.
- **Call.** On Windows a routine that is not emulated is called in its DLL by
  name (the `Alias`, or the declared name, then the same with an `A` suffix),
  with the platform's calling convention. Up to twelve parameters are passed as
  integer-sized values.
  - `ByVal` `Long`, `Integer`, `Byte` and `Boolean` pass their value; a `ByRef`
    one passes a pointer to a temporary that is copied back into the caller's
    variable.
  - A `String` is passed as a NUL-terminated ANSI buffer; a `ByRef` string is
    copied back at its full length (the callee's NUL and what follows stay in
    the string, as in VB).
  - An element of an array of numbers (`Byte`, `Integer`, `Long`, `Boolean`,
    `Single`, `Double`, `Currency`, `Date`) or of records passed to a `ByRef`
    parameter (`Call F(bytes(0), n)`, `Polygon(hdc, pts(0), n)`) passes the
    address of the element in a contiguous copy of the array, each element
    with the width of its type; the elements that the routine changes there
    are copied back. The array may be a field of a record (`r.L(1)`), of
    fixed or dynamic size, and may have more dimensions: the first index
    then runs fastest, as in memory in VB6. This is how VB6 code hands a
    buffer to the API (`RtlMoveMemory`, `BCryptGenRandom`). Compiled
    programs pass the array through the runtime and take it back.
  - A user-defined type is passed as a pointer to its fields in declaration
    order as VB6 has them in memory (`LenB`: each aligned to its size, a
    `Double` to 4 bytes) and copied back. One that holds a `String` is not
    supported.
  - A `Single` or `Double` goes `ByVal` as the platform passes it (x86 on
    the stack, a `Double` in two words; x64 in XMM0 to XMM3 by position,
    then on the stack; ARM64 in V0 to V7, counted apart from the whole
    numbers), and `ByRef` as a pointer to a temporary copied back.
  - The result `Long`, `Integer`, `Byte`, `Boolean`, `Single` or `Double`
    becomes the function value.
- **GDI.** With the Win32 host the `hDC` property of a form or picture box is
  the device context of its drawing surface, so `BitBlt`, `SetPixelV`,
  `GetPixel`, `StretchBlt` and the like draw on and read it; the surfaces are
  repainted after every DLL call. The headless host has no device context
  (`hDC` is 0).
- **Errors.** A DLL that cannot be loaded raises 48 ("Error in loading DLL");
  a missing export, an unsupported parameter (`Any`
  other than an array element, `Variant`, fixed-length strings, whole
  arrays), more than twelve parameters or, on ARM64, more than eight
  `Single` and `Double` parameters
  raises 453.
- **`AddressOf`.** `AddressOf Proc`, for a procedure of a standard module,
  is a `Long`: the address of a stdcall routine that runs the procedure when
  the DLL calls it, with the arguments its parameters take (`ByVal` whole
  numbers; `ByRef` ones read and written back through the pointer) and its
  result returned. On 64-bit Windows the address lies below 2 GB, so a
  `Long` holds it. The same procedure gives the same address. Compiled code
  calls the procedure through a forwarder in a class the compiler adds
  (`WfcCallbacks`), whose thunk takes the arguments.
- **Other platforms.** The call always raises 453.

## Known limits

Unicode (`W`) entry points are not reached by an `A` declaration. A callback
takes whole numbers `ByVal` and any number `ByRef`, not a `Single` or
`Double` `ByVal`; a program hands out at most 32 procedures, each with at
most ten parameters. Compiled code takes `Long`, `Integer`, `Byte`,
`Boolean`, `Single` and `Double` parameters (a procedure with others, or
with optional or array parameters, keeps the project in the interpreter);
the Windows 2000 runtime raises 5.

## Verification

Corpus `199-declare-dll-calls` (a cursor query with a user-defined type, a
`ByVal` string, a `ByRef` buffer, a missing export and a missing DLL);
corpus `239-declare-array-buffer` and native `78-declare-array-buffer`
(array elements as buffers to `RtlMoveMemory`, `RtlFillMemory` and
`RtlZeroMemory` across `Byte`, `Integer` and `Long` arrays, and `ByVal`
elements); native `102-declare-array-places` (arrays of records, inside
records and of more dimensions, as measured with VB6);
`TC-MP0010-declare-floats` and `-native` (a test DLL of stdcall
routines taking and returning `Single` and `Double` among whole numbers, in
registers and on the stack, `ByVal` and `ByRef`); `TC-MP0010-addressof`
(`CallWindowProc`, `EnumWindows` and a routine of the test DLL calling back
procedures with `ByVal` and `ByRef` arguments, and a `Private Sub`), with
`-native` comparing the compiled program.

## Implementation Record

Implemented in `src/interpreter/dllcall.cpp` and the native runtime; verified
by corpus 199 and 239, native 78 and `TC-MP0010-declare-floats`.
Floating-point arguments and `AddressOf` since MP-0010 WP-5.

Status set by the MP-0010 requirement triage
(`planning/MP-0010-requirement-triage.md`, 2026-12-02).
