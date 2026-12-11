# REQ-0179 — Source-visible VBA constant enumerations

## Requirement

The MP-0002 evaluator shall resolve the following case-insensitive `Vb*`
constant names to their type-library values as source-visible `Long`
expressions, and shall treat each as a reserved identifier so source cannot
redeclare it (`WFC0017`):

- `VbCompareMethod` (`REQ-0089`): `vbBinaryCompare`, `vbTextCompare`,
  `vbDatabaseCompare`;
- `VbVarType` (`REQ-0080`): `vbEmpty`, `vbNull`, `vbInteger`, `vbLong`,
  `vbSingle`, `vbDouble`, `vbCurrency`, `vbDate`, `vbString`, `vbObject`,
  `vbError`, `vbBoolean`, `vbVariant`, `vbDataObject`, `vbDecimal`, `vbByte`,
  `vbUserDefinedType`, `vbArray`;
- `VbStrConv` (`REQ-0084`): `vbUpperCase`, `vbLowerCase`, `vbProperCase`,
  `vbWide`, `vbNarrow`, `vbKatakana`, `vbHiragana`, `vbUnicode`,
  `vbFromUnicode`;
- `VbTriState` (`REQ-0092`): `vbUseDefault`, `vbTrue`, `vbFalse`;
- `VbCallType` (`REQ-0093`): `vbMethod`, `vbGet`, `vbLet`, `vbSet`;
- `VbFileAttribute` (`REQ-0083`): `vbNormal`, `vbReadOnly`, `vbHidden`,
  `vbSystem`, `vbVolume`, `vbDirectory`, `vbArchive`, `vbAlias`;
- `VbMsgBoxResult` (`REQ-0082`): `vbOK`, `vbCancel`, `vbAbort`, `vbRetry`,
  `vbIgnore`, `vbYes`, `vbNo`;
- `VbDayOfWeek` (`REQ-0085`): `vbUseSystemDayOfWeek`, `vbSunday`, `vbMonday`,
  `vbTuesday`, `vbWednesday`, `vbThursday`, `vbFriday`, `vbSaturday`;
- `VbMsgBoxStyle` (`REQ-0081`): `vbOKOnly`, `vbOKCancel`, `vbAbortRetryIgnore`,
  `vbYesNoCancel`, `vbYesNo`, `vbRetryCancel`, `vbCritical`, `vbQuestion`,
  `vbExclamation`, `vbInformation`, `vbDefaultButton1`–`vbDefaultButton4`,
  `vbApplicationModal`, `vbSystemModal`, `vbMsgBoxHelpButton`, `vbMsgBoxRight`,
  `vbMsgBoxRtlReading`, `vbMsgBoxSetForeground`;
- `VbAppWinStyle` (`REQ-0088`): `vbHide`, `vbNormalFocus`, `vbMinimizedFocus`,
  `vbMaximizedFocus`, `vbNormalNoFocus`, `vbMinimizedNoFocus`;
- `VbFirstWeekOfYear` (`REQ-0086`): `vbUseSystem`, `vbFirstJan1`,
  `vbFirstFourDays`, `vbFirstFullWeek`;
- `VbCalendar` (`REQ-0090`): `vbCalGreg`, `vbCalHijri`;
- `VbDateTimeFormat` (`REQ-0091`): `vbGeneralDate`, `vbLongDate`, `vbShortDate`,
  `vbLongTime`, `vbShortTime`;
- `VbIMEStatus` (`REQ-0087`): the `vbIME*` and `vbIMEMode*` members with their
  type-library values;
- General constants (`REQ-0094`): the integer `vbObjectError`, and the string
  constants `vbNullString`, `vbNullChar`, `vbCrLf`, `vbNewLine`, `vbCr`, `vbLf`,
  `vbBack`, `vbFormFeed`, `vbTab`, and `vbVerticalTab`, each resolving to its
  exact stored bytes.

The constants of every other enumeration of the type libraries of VBA, VBRUN,
`stdole`, `MSComctlLib`, `MSComCtl2`, `MSComDlg` and `MSWinsockLib`
(`vbSrcCopy`, `vbCenter`, `tvwChild`, `cc2FixedSingle`, `cdlPDCollate`, ...)
shall resolve as well, after every name of the program: they are not reserved,
so a program may declare a name equal to one of them.

- Every constant of an enumeration is a `Long` (`vbYesNo * 10000` is 40000).
- A constant may be named through its enumeration, its library or both
  (`AlignmentConstants.vbCenter`, `VBRUN.vbCenter`,
  `VBRUN.AlignmentConstants.vbCenter`). Through its enumeration it has the value
  it has there: `DragConstants.vbCancel` is 0, `vbCancel` is 2.
- The name of an enumeration, with or without its library, is a type name: a
  `Long`.

WFC knows the constants of the control libraries without a reference to them in
the project; VB6 needs the reference.

## Scope

These members are exposed for source compatibility so VB and VBA code that
references them compiles and evaluates. They carry no runtime behavior beyond
their integer value; the functions and objects that consume them (for example
`MsgBox`, file-system enumeration, and date services) remain deferred with the
value types and host services the evaluator does not yet model.

## Verification

Unit tests print representative members of each enumeration and confirm the
reserved-name diagnostic for a redeclaration attempt.
Corpus 279 holds the output of VB6 for constants of each kind.
`TC-MP0002-vba-constants-cli` covers a cross-enumeration sample through
`wfc --eval`.

## Traceability

This requirement implements the source-visible constant portions of `REQ-0080`,
`REQ-0081`, `REQ-0082`, `REQ-0083`, `REQ-0084`, `REQ-0085`, `REQ-0086`,
`REQ-0087`, `REQ-0088`, `REQ-0089`, `REQ-0090`, `REQ-0091`, `REQ-0092`,
`REQ-0093`, and `REQ-0094`.
