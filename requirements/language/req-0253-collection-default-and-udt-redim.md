# REQ-0253 — `Collection` default member and `ReDim` of UDT arrays

## Statement

- `c(index)` / `c("key")` read a `Collection`'s default `Item` member.
- `c(index)(i) = x` writes in a copy of the array the `Collection` holds, which
  stays as it was; an object in that array is the object itself. So does
  `Set c(index)(i) = object`. Elements of arrays in a Variant, an array or a
  record are changed where they are. An index on a value that is no array is
  error 13 (91 for `Nothing`), a wrong number of subscripts error 9.
- `ReDim` / `ReDim Preserve` of a dynamic array of a user-defined type gives
  every new slot its own instance (closes the gap noted in `REQ-0241`).

## Scope

The default-member shortcut is limited to the built-in `Collection`; general
`Attribute ... VB_UserMemId = 0` default members in user classes are not
implemented (the project loader blanks `Attribute` lines).

## Verification

`tests/evaluator_tests.cpp`; `TC-MP0002-collection-default-cli`;
`TC-MP0002-corpus-332-collection-array-element`, `-335-element-errors` and
`-336-set-nested-element` (all also compiled).
