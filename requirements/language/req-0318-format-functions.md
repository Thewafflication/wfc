# REQ-0318 — Format and its kin answer as Visual Basic 6 does

**Content type:** Project requirement

**Status:** Implemented

**Milestone:** MP-0010 — Distribution, Libraries and Command Line

**Source:** The owner's instruction that WFC behave exactly as Visual Basic 6
does, measured with `evidence/reference/format-probe`.

**Depends on:** REQ-0316

## Requirement

`Format`, `FormatNumber`, `FormatCurrency`, `FormatPercent` and
`FormatDateTime` shall answer for a value of any kind and a picture of any
family what Visual Basic 6.00.8176 gives. 3,105 calls (27 kinds of value, 77
pictures and the extra arguments) were run under Visual Basic 6; the answers
are in `evidence/reference/format-probe/vb6-reference.txt`.

- **Null** gives the empty String for every picture (and `FormatDateTime` of a
  Null too).
- **The kind of picture decides what a value is.** For a text picture (`@ & < >
  !`) a Boolean is `True` or `False` and a Date is its text; for any other
  picture a Boolean is -1 or 0, a Date is its serial and a String that is a
  number is that number. A numeric value with a date picture (`ddddd`,
  `Long Date`, `ttttt`, `w`, ...) is a date serial; a serial outside the range
  of a Date is error 6.
- **Text pictures.** The empty String gives the empty String; `!` keeps the
  last characters of a text that is longer than the picture.
- **Numeric pictures.** A value that rounds to zero in the places of its own
  section takes the zero section; `*x` is a fill character and shows nothing;
  a zero in a scientific picture shows its first digit (`0.E+0`).
- **Currency.** The negative amount of `Currency` and of `FormatCurrency` (by
  default) is in parentheses; an omitted argument of `FormatNumber`,
  `FormatCurrency` and `FormatPercent` takes the default of the system.
- **`Format`** takes up to four arguments (first day of the week and first week
  of the year); `y` of a negative serial counts from the day of its integer
  part.
- **`FormatDateTime`** with a style outside 0 to 4 is error 5 whatever the
  value, before the value is looked at.

### Pictures of every kind

A second probe (`evidence/reference/picture-probe`, 14,405 calls, measured
2026-12-11 with `VB6.EXE /make`) gives random pictures of every kind with values
of every type. Its rules:

- **The kind of a picture** is that of the first character of it, in any
  section, that has a meaning: `0`, `#` or `.` a number; `@ & < > !` text; a
  part of a date (`d m y h n s w q c ttttt AM/PM A/P`, `/` and `:`) a date. A
  picture of literals only is one for numbers.
- **A String** is read as a number first and as a date second, a date first
  for a date picture (`Format("12.5", "hh:nn")` is `12:05`). A String that is
  neither stays as it is, whatever the picture.
- **Literals.** Outside text pictures every other character is itself, `\x`
  and `"text"` are literal, `*x` and a trailing `\` are nothing, `[` hides up
  to its `]` (and the rest when there is none). A section of literals only
  shows no number, with a `-` before it for a negative value.
- **Sections.** An empty section (also one of `*x` only) leaves its values to
  the first; an empty first section gives nothing. A value that rounds to zero
  takes the zero section, the first when there is none. Null and Empty take
  the fourth section of a numeric picture and the second of a text picture.
- **Numbers.** Exact digits: a Decimal or a Currency keeps all of its, a Double
  15 and a Single 7, rounded half away from zero. A `#` after a `0` shows a
  zero. A `,` between placeholders groups by three; at the end of the whole
  part it divides by 1000; before any placeholder it is a literal. `%`
  multiplies by 100 once a placeholder has come before it. `E+` and `E-` after
  a placeholder or the point make an exponent with at least as many digits as
  there are places up to its last `0`; an `E` at the end is dropped.
- **Text.** The text fills its places from the right (`!`: from the left,
  keeping its last characters); what does not fit follows the picture. `<` and
  `>` in one picture cancel each other.
- **Dates.** The longest part wins (`mmmmm` is `mmmm` and `m`); `m` right after
  an hour is minutes; a year has four digits (`3/4/0150`); `w` and `ww` follow
  the third and fourth arguments of `Format`.

The calls WFC still answers differently are in `known-differences.txt` there,
with the reasons (pictures no program writes; the week-53 error of OLE
Automation).

## Verification

**Method:** Test

`TC-MP0010-picture-probe-interpret` and `-native`
(`tests/picture_probe/Test-PictureProbe.ps1`) generate the picture probe
(`scripts/New-PictureProbe.ps1`), run it under WFC and compare every answer
with the capture of Visual Basic 6, whose provenance is checked by
`scripts/vb6_probe_record.py`.

`TC-MP0002-format-probe-interpret` and `-native` generate the probe
(`scripts/New-FormatProbe.ps1`), run it under WFC and compare all lines with
the reference.
