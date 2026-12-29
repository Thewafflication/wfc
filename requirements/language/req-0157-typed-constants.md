# REQ-0157 — Typed constant subset

**Status:** Implemented
**Milestone:** MP-0002 — Core VB/VBA Language Execution
**Depends on:** REQ-0140 through REQ-0142

## Requirement

`wfc --eval` shall declare immutable module constants in this form:

```vb
Const <name> As Long = <constant expression>
Const <name> As String = <constant expression>
Const <name> As Boolean = <constant expression>
```

Initializers may use literals, operators, parentheses, and previously declared
constants. The initializer type must exactly match the declared type. Constant
names are case-insensitive, participate in expressions, and cannot be assigned
after declaration.

This increment excluded inferred types (`REQ-0227` later added them),
multiple declarations per statement, and procedure-local constants.
Initializers that reference mutable variables remain excluded.

## Diagnostics

| Code | Condition |
| --- | --- |
| `WFC0062` | An assignment targets a constant. |
| `WFC0063` | A constant declaration appears inside a control-flow block. |
| `WFC0064` | A constant initializer references a mutable variable. |

Existing declaration, duplicate-name, reserved-name, initializer, and
type-mismatch diagnostics remain applicable.

## Verification

- `tests/evaluator_tests.cpp` covers every supported type, constant references,
  immutability, scope rejection, and mutable-reference rejection.
- `TC-MP0002-const-cli` evaluates a derived constant through `wfc --eval`.
- `TC-REQ0157-constant-probe-interpret` and `-native`: 1,035 answers of Visual
  Basic 6 about constants of every type, the operators between them and their
  conversion to a declared type (`evidence/reference/constant-probe`).

## Constants of compiled code

The compiler evaluates constants itself, with the result types of the
arithmetic probe: Boolean, Byte, Integer, Long, Single, Double, Currency, Date
and String, declared or inferred. It refuses a `Decimal` constant and one that
needs the text of a Date, which follows the settings of the PC; such a project
runs in the interpreter.
