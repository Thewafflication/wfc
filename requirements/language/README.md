# Core VB Language Requirements

**Content type:** Project requirement index

**Status:** Proposed

This requirement set defines source-language behavior implemented during
MP-0002. Each increment states its exact compatibility boundary so passing a
narrow corpus cannot be mistaken for complete VB6 language support.

## Diagnostics

- [Diagnostic catalog](diagnostics.md) is the authoritative registry of every
  `WFC` diagnostic code: its message, whether `On Error` can catch it, the
  requirements that define it, retired codes, and the reserved
  `WFC9000`–`WFC9099` legacy-feature range. `TC-MP0002-diagnostic-catalog`
  keeps it in step with the source.

## Requirements

- [REQ-0140 — Core expression execution subset](req-0140-core-expression-subset.md)
  defines the first typed expression grammar, values, operators, results, and
  stable failures accepted by the `Print` evaluator.
- [REQ-0141 — Module statement and variable subset](req-0141-module-statements-and-variables.md)
  defines sequential execution, typed module variables, assignments, comments,
  and multi-line output for the second MP-0002 increment.
- [REQ-0142 — Boolean and comparison expression subset](req-0142-boolean-and-comparison-expressions.md)
  defines Boolean values, comparisons, logical operators, precedence, and
  strict type failures for the third MP-0002 increment.
- [REQ-0143 — Single-line conditional statement subset](req-0143-single-line-conditional-statements.md)
  defines Boolean-gated `If ... Then ... Else` execution and branch diagnostics
  for the fourth MP-0002 increment.
- [REQ-0144 — Block conditional statement subset](req-0144-block-conditional-statements.md)
  defines multiline `If ... Then` / `Else` / `End If` execution and structural
  diagnostics for the fifth MP-0002 increment.
- [REQ-0145 — Block ElseIf branch subset](req-0145-block-elseif-branches.md)
  defines ordered `ElseIf` selection, first-match execution, and branch
  diagnostics for the sixth MP-0002 increment.
- [REQ-0146 — While...Wend loop subset](req-0146-while-wend-loops.md)
  defines pre-test repetition, nested loop execution, and loop diagnostics for
  the seventh MP-0002 increment.
- [REQ-0147 — Pre-test Do loop subset](req-0147-pretest-do-loops.md)
  defines `Do While` and `Do Until` execution and diagnostics for the eighth
  MP-0002 increment.
- [REQ-0148 — Post-test Do loop subset](req-0148-posttest-do-loops.md)
  defines `Loop While` and `Loop Until` execution and diagnostics for the ninth
  MP-0002 increment.
- [REQ-0149 — Rem comment subset](req-0149-rem-comments.md) defines
  case-insensitive, statement-level `Rem` comments for the tenth MP-0002
  increment.
- [REQ-0150 — Exit Do subset](req-0150-exit-do.md) defines structured,
  innermost-loop termination for the eleventh MP-0002 increment.
- [REQ-0151 — For...Next loop subset](req-0151-for-next-loops.md) defines
  declared-`Long` counter iteration for the twelfth MP-0002 increment.
- [REQ-0152 — Exit For subset](req-0152-exit-for.md) defines structured,
  innermost counter-loop termination for the thirteenth MP-0002 increment.
- [REQ-0153 — Select Case equality subset](req-0153-select-case.md) defines
  ordered, same-type equality branches for the fourteenth MP-0002 increment.
- [REQ-0154 — Select Case value-list subset](req-0154-select-case-value-lists.md)
  defines comma-separated equality alternatives for the fifteenth MP-0002
  increment.
- [REQ-0155 — Select Case range subset](req-0155-select-case-ranges.md) defines
  inclusive numeric and string ranges for the sixteenth MP-0002 increment.
- [REQ-0156 — Select Case Is subset](req-0156-select-case-is.md) defines
  relational branch clauses for the seventeenth MP-0002 increment.
- [REQ-0313 — Select Case compares as Visual Basic 6 does](req-0313-select-case-comparison.md)
  defines how a selector is compared with a Case value, measured under Visual
  Basic 6 (it revises REQ-0153 to REQ-0156).
- [REQ-0314 — The comparison operators compare as Visual Basic 6 does](req-0314-comparison-operators.md)
  defines how `=`, `<` and `>` compare two operands of any kinds, measured
  under Visual Basic 6 (it revises REQ-0142).
- [REQ-0315 — The arithmetic and logical operators work as Visual Basic 6 does](req-0315-arithmetic-and-logical-operators.md)
- [REQ-0316 — The functions of the library answer as Visual Basic 6 does](req-0316-library-functions-on-variants.md)
- [REQ-0317 — The properties of the MSComctlLib controls answer as Visual Basic 6 does](req-0317-comctl-properties.md)
- [REQ-0318 — Format and its kin answer as Visual Basic 6 does](req-0318-format-functions.md)
- [REQ-0319 — The library functions answer for edge arguments as Visual Basic 6 does](req-0319-library-edge-arguments.md)
- [REQ-0320 — Statements, objects and errors behave as in Visual Basic 6](req-0320-statement-behaviour.md)
- [REQ-0323 — `wfc build` makes an ActiveX DLL](req-0323-activex-dll.md)
- [REQ-0328 — `wfc build` makes an ActiveX control](req-0328-activex-control.md)
  defines the type, value or error of `+ - * / \ Mod ^ & And Or Xor Eqv Imp`,
  measured under Visual Basic 6 (it revises how REQ-0268 writes a small
  number).
- [REQ-0157 — Typed constant subset](req-0157-typed-constants.md) defines
  immutable `Long`, `String`, and `Boolean` values for the eighteenth MP-0002
  increment.
- [REQ-0158 — Option Explicit subset](req-0158-option-explicit.md) defines
  strict module directive placement for the nineteenth MP-0002 increment.
- [REQ-0159 — Option Compare subset](req-0159-option-compare.md) defines binary
  and ASCII case-insensitive string comparison for the twentieth MP-0002
  increment.
- [REQ-0160 — Len function subset](req-0160-len-function.md) defines the first
  callable VBA string function for the twenty-first MP-0002 increment.
- [REQ-0161 — String case function subset](req-0161-string-case-functions.md)
  defines ASCII `LCase` and `UCase` calls for the twenty-second MP-0002
  increment.
- [REQ-0162 — String trim function subset](req-0162-string-trim-functions.md)
  defines `Trim`, `LTrim`, and `RTrim` calls for the twenty-third MP-0002
  increment.
- [REQ-0163 — String slice function subset](req-0163-string-slice-functions.md)
  defines `Left` and `Right` calls and multi-argument call parsing for the
  twenty-fourth MP-0002 increment.
- [REQ-0164 — Mid function subset](req-0164-mid-function.md) defines one-based
  substring extraction and optional call arguments for the twenty-fifth
  MP-0002 increment.
- [REQ-0165 — Character code function subset](req-0165-character-code-functions.md)
  defines ASCII `Asc` and `Chr` conversion for the twenty-sixth MP-0002
  increment.
- [REQ-0166 — StrReverse function subset](req-0166-strreverse-function.md)
  defines deterministic byte reversal for the twenty-seventh MP-0002
  increment.
- [REQ-0167 — VbCompareMethod expression subset](req-0167-vb-compare-method.md)
  defines the three named comparison constants and explicit `InStr`/`StrComp`
  comparison selection for the twenty-eighth MP-0002 increment.
- [REQ-0168 — Replace options subset](req-0168-replace-options.md) defines
  one-based start, bounded replacement counts, and explicit comparison for the
  twenty-ninth MP-0002 increment.
- [REQ-0169 — InStrRev function subset](req-0169-instrrev-function.md) defines
  reverse string search and its optional start/comparison arguments for the
  thirtieth MP-0002 increment.
- [REQ-0170 — Val Long subset](req-0170-val-long.md) defines decimal-prefix
  parsing into the current `Long` value model for the thirty-first MP-0002
  increment.
- [REQ-0171 — Integer math function subset](req-0171-integer-math-functions.md)
  defines `Abs` and `Sgn` for `Long` values in the thirty-second MP-0002
  increment.
- [REQ-0172 — CStr function subset](req-0172-cstr-function.md) defines String
  conversion for every current value type in the thirty-third MP-0002
  increment.
- [REQ-0173 — CLng function subset](req-0173-clng-function.md) defines Long,
  Boolean, and strict decimal String conversion for the thirty-fourth MP-0002
  increment.
- [REQ-0174 — CBool function subset](req-0174-cbool-function.md) defines Boolean,
  Long, and strict Boolean/decimal String conversion for the thirty-fifth
  MP-0002 increment.
- [REQ-0175 — CByte function subset](req-0175-cbyte-function.md) defines bounded
  Long-to-Byte conversion for the thirty-sixth MP-0002 increment.
- [REQ-0176 — Scalar Information function subset](req-0176-scalar-information-functions.md)
  defines the Information-module behavior representable by the current scalar
  value model, including `RGB` color packing.
- [REQ-0177 — Byte-string function subset](req-0177-byte-string-functions.md)
  defines `LenB`, `AscB`, and `ChrB` over MP-0002's current byte-string model.
- [REQ-0178 — StrConv case-conversion subset](req-0178-strconv-function.md)
  defines the representable ASCII case-mapping modes and their `VbStrConv`
  constants.
- [REQ-0179 — Source-visible VBA constant enumerations](req-0179-source-visible-vba-constants.md)
  defines the complete source-visible `Vb*` and general constant table.
- [REQ-0180 — Round function](req-0180-round-function.md) defines nearest-even
  rounding for the current numeric model and bounded decimal-place selection.
- [REQ-0181 — Double numeric value type](req-0181-double-numeric-type.md)
  introduces fractional literals, promoted arithmetic, comparison, rendering,
  and conversion behavior.
- [REQ-0182 — CDbl and CSng conversions](req-0182-double-conversions.md)
  defines current-scalar conversion to `Double` and Single-precision narrowing.
- [REQ-0183 — Floating-point math functions](req-0183-floating-point-math-functions.md)
  defines `Sqr`, `Sin`, `Cos`, `Tan`, `Atn`, `Exp`, and `Log` over the current
  numeric model.
- [REQ-0184 — Double declarations and introspection](req-0184-double-declarations.md)
  extends typed variables, constants, `TypeName`, and `VarType` to `Double`.
- [REQ-0185 — Representable numeric literal suffixes](req-0185-numeric-literal-suffixes.md)
  defines `#` (`Double`) and `&` (`Long`) numeric literal forms.
- [REQ-0186 — Representable identifier type-declaration characters](req-0186-identifier-type-characters.md)
  defines `#`, `&`, and `$` declarations and type assertions.
- [REQ-0187 — Int and Fix over Long and Double](req-0187-int-fix-double.md)
  defines floor/truncation semantics for the current numeric model.
- [REQ-0188 — Str over Long and Double](req-0188-str-double.md) defines
  sign-space conversion for both current numeric value types.
- [REQ-0189 — Hex and Oct over Long and Double](req-0189-radix-double.md)
  defines banker's-rounded radix conversion for both numeric value types.
- [REQ-0190 — CVar scalar identity conversion](req-0190-cvar-scalar.md)
  defines Variant identity conversion for every currently representable scalar
  value type.
- [REQ-0191 — MacID four-byte conversion](req-0191-macid-function.md) defines
  source-visible Macintosh four-character-code packing in the current byte
  string and `Long` model.
- [REQ-0192 — Error message function subset](req-0192-error-function.md)
  defines selected stable VBA run-time error descriptions and the documented
  fallback for undefined valid numbers.
- [REQ-0193 — Format named numeric styles](req-0193-format-named-styles.md)
  defines the eight named `Format`/`Format$` styles over the current `Long`,
  `Double`, and `Boolean` value model.
- [REQ-0194 — Rnd and Randomize](req-0194-rnd-randomize.md) defines the
  reference-verified default `Rnd` sequence and a WFC-owned deterministic
  reseed contract for `Randomize`/`Rnd(negative)`.
- [REQ-0195 — Single numeric value type](req-0195-single-numeric-type.md)
  defines the distinct `Single` type: the `!` literal suffix and identifier
  character, `Dim`/`Const As Single`, `Long`/`Single`/`Double` arithmetic
  promotion, and extending every existing `Long`/`Double` intrinsic to accept
  `Single`.
- [REQ-0196 — Currency numeric value type](req-0196-currency-numeric-type.md)
  defines the distinct `Currency` type: a scaled-int64 fixed-point
  representation with exact (not floating-point) arithmetic, the `@` literal
  suffix and identifier character, `Dim`/`Const As Currency`, four-way
  `Long`/`Currency`/`Single`/`Double` arithmetic promotion, `CCur`, and
  extending every existing numeric intrinsic to accept `Currency`.
- [REQ-0197 — Scalar Variant value type](req-0197-variant-scalar-type.md)
  defines the scalar `Variant`: `Dim x As Variant`/bare `Dim x` freely
  retyping across every representable value type, the `Null`/`Empty`
  literals and states, `IsNull`/`IsEmpty`, and three-valued (Kleene) logic
  propagation of `Null` through every operator and condition check.
- [REQ-0198 — Decimal numeric value type](req-0198-decimal-numeric-type.md)
  defines the distinct `Decimal` type reachable only through `Variant`: an
  exact 96-bit-mantissa, variable-scale (0-28) representation matching COM's
  `DECIMAL`, `CDec`, and exact `+`/`-`/`*`/`/` arithmetic with banker's
  rounding.
- [REQ-0199 — Integer numeric value type](req-0199-integer-numeric-type.md)
  defines the distinct 16-bit `Integer` type: the `%` literal suffix and
  identifier character, `Dim`/`Const As Integer`, checked narrowing from
  `Long`/`Single`/`Currency`/`Double`, `Integer` < `Long` < `Currency` <
  `Single` < `Decimal` < `Double` arithmetic promotion, `CInt` now returning
  a genuine `Integer`, and extending every existing numeric intrinsic to
  accept `Integer`.
- [REQ-0200 — Minimal object-reference stub](req-0200-minimal-object-reference.md)
  defines `Nothing` as a distinct value state, `Dim x As Object`, the `Set`
  statement (the only legal way to assign an object reference), the `Is`
  operator for object identity, and `IsObject`/`TypeName`/`VarType`
  returning real results for it.
- [REQ-0201 — Fixed-size one-dimensional arrays](req-0201-fixed-size-arrays.md)
  defines `Dim arr(n)`/`Dim arr(lo To hi) As Type` arrays over the
  `Integer`/`Long`/`Double`/`Single`/`Currency`/`String`/`Boolean` element
  types, indexed read/write, `LBound`/`UBound`, and `IsArray`/`TypeName`/
  `VarType` returning real results for arrays.
- [REQ-0202 — User-defined Sub/Function procedures](req-0202-user-defined-procedures.md)
  defines module-level `Sub`/`Function` declarations callable from anywhere
  in the module (a pre-scan pass, forward reference, recursion), `ByVal`/
  `ByRef` parameters, per-call local variable scope, `Function` return via
  self-name assignment, `Exit Sub`/`Exit Function`, and the `Call`
  statement.
- [REQ-0203 — Class modules foundation](req-0203-class-modules.md) defines
  class modules supplied as separate sources alongside the standard module
  (`wfc --class <Name> <source>`), covering field declarations, `Sub`/
  `Function` methods, `Property Get`/`Let`/`Set` accessors, `New`/
  `Dim x As New ClassName`/`Dim x As ClassName`, `.` member access,
  unqualified sibling-member calls (implicit `Me`), and `Is`/`TypeName`/
  `VarType`/`IsObject` for a live instance.
- [REQ-0204 — The Me keyword and Class_Initialize/Class_Terminate](req-0204-me-and-class-lifecycle.md)
  defines the explicit `Me` keyword and the `Class_Initialize`/
  `Class_Terminate` lifecycle hooks REQ-0203 deferred: `Class_Initialize`
  runs automatically at `New`, after fields are initialized; `Class_Terminate`
  runs when a variable is found to hold an instance's last reference (at
  `Set`, at the end of a call for that call's own locals, and at the end of
  a successful program for module-level variables) — a documented
  approximation of VB6's reference-counted lifetime, not full COM-style
  refcounting.
- [REQ-0205 — Class-module refinements](req-0205-class-module-refinements.md)
  defines three further REQ-0203 follow-ups: an unqualified sibling
  `Property Let`/`Set` write (local variables/parameters correctly shadow a
  same-named property); class-typed and `As Object` fields and `Function`/
  `Property Get` return types, with forward references between classes
  resolved regardless of `--class` order (a two-pass `scan_classes`); and
  indexed `Property Get`/`Let`/`Set` accessors (`obj.Name(args)`, alongside
  the existing zero-parameter form).
- [REQ-0206 — Optional/ParamArray/Static parameters and Public/Private
  visibility](req-0206-procedure-modifiers.md) extends both module-level
  procedures and class members with `Optional [= default]` parameters,
  `ParamArray` (collecting trailing call arguments into a fresh array),
  `Static` locals (persisting across separate calls to the same
  procedure), and `Public`/`Private` visibility (a bare `Dim` class field
  is now implicitly `Private`; a `Private` member is accessible from any
  method of the *same class*, on any instance, and nowhere else).
- [REQ-0207 — Dynamic arrays: ReDim and ReDim Preserve](req-0207-dynamic-arrays.md)
  defines `Dim identifier()` (an unallocated dynamic array) and the
  `ReDim [Preserve] identifier(<bound>)` statement that allocates or
  reallocates it, extending `REQ-0201`'s fixed-size array foundation.
- [REQ-0208 — Erase statement](req-0208-erase-statement.md) defines
  `Erase identifier[, identifier...]`, resetting a fixed-size array's
  elements in place or fully deallocating a dynamic array.
- [REQ-0209 — For Each over an array](req-0209-for-each.md) defines
  `For Each identifier In arrayExpression ... Next`, iterating an array's
  elements in order, sharing `Exit For` and `Next`-matching with the
  numeric `For` loop.
- [REQ-0210 — Multi-dimensional arrays (fixed-size)](req-0210-multidimensional-arrays.md)
  defines `Dim identifier(bound1, bound2, ...) As Type`, indexed read/write,
  and a dimension-argument form of `LBound`/`UBound`, extending
  `REQ-0201`'s one-dimensional foundation.
- [REQ-0211 — Array-typed Sub/Function parameters](req-0211-array-parameters.md)
  defines `name() As Type` as an always-ByRef, dimension-count-agnostic
  array parameter, whose mutations (including a `ReDim` inside the callee)
  write back to the caller's array.
- [REQ-0212 — Variant- and Object-element arrays](req-0212-variant-object-arrays.md)
  defines `Dim identifier(...) As Variant`/`As Object`, giving array
  elements per-element `Variant`-retyping or `Set`-only `Object` behavior
  matching the corresponding scalar type.
- [REQ-0213 — Calling a niladic function without parentheses](req-0213-parenless-calls.md)
  defines a zero-argument, parenthesis-free call to an intrinsic function,
  a module-level `Function`, or an unqualified sibling class method, plus
  `Call name` with zero arguments as a statement.
- [REQ-0214 — Class-typed array elements](req-0214-class-typed-array-elements.md)
  defines `Dim identifier(...) As SomeClass`, extending `REQ-0212`'s
  generic `As Object`-element array with a class-match check on `Set`.
- [REQ-0215 — Variant- and Object-element array parameters](req-0215-variant-object-array-parameters.md)
  defines `name() As Variant`/`As Object` as an array-typed parameter,
  extending `REQ-0211` with `REQ-0212`'s element kinds.
- [REQ-0216 — Array-typed Function return](req-0216-array-return-type.md)
  defines `Function name(...) As Type()`, whose return slot starts as an
  unallocated dynamic array the body can assign or `ReDim` directly.
- [REQ-0217 — Parenthesis-free statement and dotted calls](req-0217-parenless-statement-calls.md)
  defines a bare `name` statement (no `Call`, zero arguments) and
  `obj.Method` without parentheses, closing the two forms `REQ-0213` left
  deferred.
- [REQ-0218 — Format custom numeric picture strings](req-0218-format-custom-numeric-picture.md)
  defines `0`/`#` digit placeholders, `,` grouping, `.` decimal point, and
  literal text for any `Format` `Style` not naming a reserved style,
  retiring `WFC0102`.
- [REQ-0219 — Dynamic multi-dimensional arrays](req-0219-dynamic-multidimensional-arrays.md)
  combines `REQ-0207`'s `ReDim`/`ReDim Preserve` with `REQ-0210`'s
  multi-dimensional shape: comma-count dimension pre-declaration
  (`Dim arr(,)`), dimension-count locking, `ReDim Preserve` restricted to
  the last dimension, and an `Erase` bug fix so a dynamic multi-dimensional
  array's per-dimension bounds are cleared along with its elements.
- [REQ-0220 — Format multi-section custom numeric pictures](req-0220-format-multisection-custom-picture.md)
  splits a custom picture on `;` into up to three positive/negative/zero
  sections, and fixes two `REQ-0218` bugs its own testing found: overflow
  digits landing past a leading literal instead of next to the
  placeholder, and comma grouping miscounted by a trailing literal.
- [REQ-0221 — Format custom picture `\` escape character](req-0221-format-picture-escape-character.md)
  makes the character right after a `\` always a literal, including
  `\;` not splitting a `REQ-0220` picture into sections and `\\`
  rendering as one literal backslash.
- [REQ-0222 — Format custom picture quoted literal text](req-0222-format-picture-quoted-text.md)
  makes every character between a pair of `"` a literal, VB6's second
  mechanism alongside `REQ-0221`'s `\`, including a quoted `;` not
  splitting a `REQ-0220` picture into sections.
- [REQ-0223 — Format custom picture `%` scaling](req-0223-format-picture-percent-scaling.md)
  makes an unescaped, unquoted `%` anywhere in a picture section scale
  the value by 100 before digit matching, the same scaling the named
  `Percent` style already applies.
- [REQ-0224 — IsMissing for an omitted Optional Variant argument](req-0224-ismissing-optional-variant.md)
  makes `IsMissing` return `True` for a no-default `Optional Variant`
  parameter the caller omitted, the one case real VB6 itself
  distinguishes; every other case (required, non-`Variant`, or
  defaulted) stays the existing constant `False`.
- [REQ-0225 — Unconditional Do...Loop](req-0225-unconditional-do-loop.md)
  lets `Do`/`Loop` carry no `While`/`Until` condition at all, repeating
  forever until `Exit Do`/`Exit For`, the same as `Do While True` but
  with no condition written.
- [REQ-0226 — Option Base](req-0226-option-base.md) makes `Option Base
  1` change a bound-less array dimension's lower bound from `0` to `1`
  (`Dim`/`ReDim` alike, every dimension of a multi-dimensional array),
  leaving an explicit `<lower> To` dimension and a `ParamArray`'s
  always-`0`-based array unaffected.
- [REQ-0227 — Inferred-type constants](req-0227-inferred-type-constants.md)
  lets `Const x = 5` infer its type from the initializer instead of
  requiring `As Type`, the real-VB6 asymmetry with a bare `Dim` (which
  defaults to `Variant` instead).
- [REQ-0228 — Class-typed and generic Object parameters](req-0228-class-typed-parameters.md)
  generalizes `As Object`/`As SomeClass`, previously only accepted for
  `Property Set`'s own value parameter, to every Sub/Function/Property
  parameter, fixing a `Class_Terminate`-skipped-at-ByRef-write-back bug
  and an omitted-Optional-Object-binds-`False` bug its own testing found.
- [REQ-0229 — Member access on Nothing inside a not-taken branch](req-0229-nothing-member-access-dry-run.md)
  stops `.member` access on a `Nothing` reference from raising
  `WFC0106` during a dead branch's own dry-run parse, matching this
  evaluator's convention of not raising value-dependent runtime errors
  for code that will not actually execute.
- [REQ-0230 — Static Variant object-lifetime fixes](req-0230-static-object-lifetime.md)
  fixes `Class_Terminate` never running for an instance reachable only
  through a `Static Variant`, both when a call's own body replaces it
  and when the program ends with it still held.
- [REQ-0231 — Static arrays and class-typed/Object locals](req-0231-static-arrays-and-object-locals.md)
  extends `Static` to a fixed-size array (1-D or multi-dimensional, no
  dynamic form) and a class-typed/generic `Object` local, reusing
  `Dim`'s own array-bound grammar and the existing class-name resolver.
- [REQ-0233 — `Implements` interfaces](req-0233-interfaces.md) adds
  `Implements InterfaceName`, widens `Set`/parameter class-match checks
  to accept any implementing class, and dispatches `.member` calls
  through an interface-typed reference to the implementing class's own
  `InterfaceName_MemberName`, including through a `Private` one.
- [REQ-0234 — `Class_Terminate` field-cascading](req-0234-class-terminate-field-cascading.md)
- [REQ-0235 — Chained field write](req-0235-chained-field-write.md)
- [REQ-0236 — `With` statement](req-0236-with-statement.md)
- [REQ-0237 — `Enum`](req-0237-enum.md)
- [REQ-0238 — Error handling and `GoTo`](req-0238-error-handling.md)
- [REQ-0239 — `Array`/`Split`/`Join`/`Filter`](req-0239-array-split-join-filter.md)
- [REQ-0240 — Conditional compilation](req-0240-conditional-compilation.md)
- [REQ-0241 — User-defined types](req-0241-user-defined-types.md)
- [REQ-0242 — `Date` type and date/time functions](req-0242-date-type.md)
- [REQ-0243 — `Collection` and bare-argument calls](req-0243-collection.md)
- [REQ-0244 — Operators and literals](req-0244-operators-and-literals.md)
- [REQ-0245 — File I/O and Print lists](req-0245-file-io.md)
- [REQ-0246 — Mid statement, financial, FormatNumber, Partition](req-0246-misc-intrinsics.md)
- [REQ-0247 — `Byte` type](req-0247-byte-type.md)
- [REQ-0248 — Declaration forms and program flow](req-0248-declarations-and-flow.md)
- [REQ-0249 — Loading `.vbp`/`.bas`/`.cls` files](req-0249-project-loading.md)
- [REQ-0250 — `TypeOf`, `Error`, `LSet`/`RSet`](req-0250-typeof-error-lset.md)
- [REQ-0251 — Class array fields](req-0251-class-array-fields.md)
- [REQ-0253 — `Collection` default member; UDT `ReDim`](req-0253-collection-default-and-udt-redim.md)
- [REQ-0254 — `Decimal` declarations](req-0254-decimal-declarations.md)
- [REQ-0255 — `Name` and `ChDir`](req-0255-name-chdir.md)
- [REQ-0256 — Binary and Random files](req-0256-binary-random-files.md)
- [REQ-0257 — Class default members](req-0257-default-members.md)
- [REQ-0258 — Module-qualified names](req-0258-module-qualified-names.md)
- [REQ-0259 — `CVErr` and `IsError`](req-0259-cverr-iserror.md)
- [REQ-0260 — Class-level `Const`, `Enum`, `Friend`](req-0260-class-const-enum-friend.md)
- [REQ-0261 — Line continuation](req-0261-line-continuation.md)
- [REQ-0262 — Remaining VBA members without a host UI](req-0262-vba-interaction-members.md)
- [REQ-0264 — `Format` of String values](req-0264-string-format.md)
- [REQ-0265 — Implicit declaration](req-0265-implicit-declaration.md)
- [REQ-0266 — `Declare` statements](req-0266-declare-statements.md)
- [REQ-0267 — UDT arrays, results, Variant copies](req-0267-udt-arrays-results.md)
- [REQ-0268 — Number rendering; program corpus](req-0268-double-rendering-and-corpus.md)
  makes a dying instance's own `Class_Terminate`-invoking drain cascade
- [REQ-0270 — Implicit scalar conversions](req-0270-implicit-conversions.md)
- [REQ-0271 — Block declarations; inline If with colons](req-0271-block-dim-inline-if.md)
  into its fields, so a field holding the last reference to another
  instance has its own `Class_Terminate` run too, recursively.
- [REQ-0272 — Class events (Event, RaiseEvent, WithEvents)](req-0272-events.md)
- [REQ-0273 — Single-line loops; more mapped errors](req-0273-inline-loops.md)
- [REQ-0274 — For over any numeric type; bare calls in inline If](req-0274-for-types.md)
- [REQ-0275 — Named arguments](req-0275-named-arguments.md)
- [REQ-0276 — DefType, untyped Function results, suffix functions](req-0276-deftype.md)
- [REQ-0277 — UDT fixed strings, Len, Get/Put of UDTs](req-0277-udt-binary-io.md)
- [REQ-0278 — Error handlers run in context; Err.Source](req-0278-handlers-in-context.md)
- [REQ-0279 — Scripting.Dictionary; default-member assignment](req-0279-dictionary.md)
- [REQ-0280 — Small integer literals are Integer](req-0280-integer-literals.md)
- [REQ-0281 — Language fidelity sweep](req-0281-language-fidelity-sweep.md)
- [REQ-0282 — Print number spacing](req-0282-print-number-spacing.md)
- [REQ-0283 — Multi-module projects and class/module integration](req-0283-multi-module-projects.md)
- [REQ-0284 — Implements interface completeness](req-0284-interface-completeness.md)
- [REQ-0285 — Headless App, Clipboard and Screen service objects](req-0285-service-objects.md)
- [REQ-0286 — Late-bound COM Automation client](req-0286-com-automation-client.md)
- [REQ-0287 — Resource files and headless Global members](req-0287-resources-and-global-members.md)
- [REQ-0288 — Type-library references and early binding](req-0288-type-library-references.md)
- [REQ-0289 — Form modules and the intrinsic-control object model](req-0289-forms-and-controls-model.md)
- [REQ-0290 — Drawing surfaces: coordinates, graphics statements, Print](req-0290-surface-drawing.md)
- [REQ-0291 — Picture objects](req-0291-pictures.md)
- [REQ-0292 — Component persistence: PropertyBag and form files](req-0292-component-persistence.md)
- [REQ-0293 — ActiveX control hosting on forms](req-0293-activex-control-hosting.md)
- [REQ-0294 — UserControl modules hosted by forms](req-0294-user-control.md)
- [REQ-0295 — WFC classes served as COM objects](req-0295-com-server.md)
- [REQ-0303 — Packaged programs](req-0303-packaged-programs.md)
- [REQ-0306 — Implicit loop variables and default-property assignment](req-0306-implicit-declaration-defaults.md)
- [REQ-0307 — Calling `Declare`d DLL routines](req-0307-declare-dll-calls.md)
- [REQ-0330 — Debugging a program on another machine](req-0330-remote-debugging.md)
- [REQ-0335 — Native Linux programs](req-0335-linux-programs.md)
