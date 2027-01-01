# REQ-0236 — `With` statement

## Statement

`With expression` ... `End With` evaluates an object expression once; inside
the block a leading `.member` (read, write, `Property Let`/`Set`, method
call, or further chained access) refers to that object. Blocks nest; `.member`
binds to the innermost.

## Scope

- The expression is an object reference or `Nothing`. Any other value enters
  the block too, and its members raise error 424. Member access on `Nothing`
  raises `WFC0106` (error 91) as usual.
- An error in the expression enters the block when the program goes on with the
  next statement (`On Error Resume Next`, or `Resume Next` in a handler). The
  block has no object then: its members raise error 91, also those of a record.
  `Resume` evaluates the expression again. Measured with VB6, in both modes.
  Visual Basic 6 itself crashes when such a block writes a String field of a
  record; here that is error 91 too.
- Not covered: `With` on a UDT, and `.member` inside a procedure called from
  the block (the callee does not see the caller's `With`).

## Verification

`tests/evaluator_tests.cpp` With case; `TC-MP0002-with-statement-cli`;
`TC-MP0002-corpus-353-with-after-error` and its `-native` twin.
