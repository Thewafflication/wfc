# REQ-0290 — Drawing surfaces: coordinates, graphics statements, `Print`

**Content type:** Project requirement

**Status:** Accepted (the limits below)

## Statement

A form and a `PictureBox` are drawing surfaces.

- **Coordinates.** `ScaleMode` (`vbUser` 0, `vbTwips` 1 (default), `vbPoints`,
  `vbPixels`, `vbCharacters`, `vbInches`, `vbMillimeters`, `vbCentimeters`)
  fixes the unit; `ScaleLeft`, `ScaleTop`, `ScaleWidth`, `ScaleHeight` read the
  current scale and, when assigned (or set by the `Scale (x1,y1)-(x2,y2)`
  statement), switch the mode to user. `Scale` alone restores twips. A design-time
  scale that differs from the client area is a user scale. `ScaleX` and
  `ScaleY` convert between modes. `CurrentX` and `CurrentY` hold the position in
  scale units.
- **Statements and methods.** `PSet`, `Line` (with `Step`, `B`, `BF`, a
  start omitted to continue from the current position), `Circle` (radius,
  color, arc start and end, aspect), `Cls`, `Scale` and `Print`, as statements
  inside the form's own code and as `Surface.Method` calls. Colors default to
  `ForeColor`; system color values map to stock colors. Operations are sent to
  the host in twips.
- **`Print` and text.** `Print` on a form or picture box (including a bare
  `Print` in form code) draws at `CurrentX/CurrentY` with the surface font, then
  moves to the next line (or along the line after a trailing `;`). The
  headless host also writes the printed text to the program output; the Win32
  host only draws. `TextWidth` and `TextHeight` measure in scale units; the
  headless host uses a deterministic proportional model.
- **Headless trace.** The headless host records each operation as a line
  (`pset #id x y color`, `line #id x1 y1 x2 y2 color [B|BF]`,
  `circle #id x y r color [start end] [aspect a]`, `text #id x y color "text"`,
  `cls #id`); the input script's `trace` command prints and clears them.

- **`Point` and `PaintPicture`.** `Point(x, y)` returns the color of the surface
  pixel (-1 outside the surface); the headless host keeps a software copy of the
  surface (one pixel per 15 twips) updated by `Cls`, `PSet`, `Line`, `Circle` and
  shapes (text and pictures leave no pixels). `PaintPicture picture, x1, y1
  [, width1, height1 [, x2, y2, width2, height2]]` draws a picture (or part of it)
  into a rectangle in scale units.

- **Fill.** `Circle` and `Line ..., B` fill their interior with `FillColor` unless
  `FillStyle` is transparent (the default, 1); `BF` always fills with the line
  color. `DrawWidth` is the pen width; only solid and transparent fills exist.

- **`Paint`** of a form, a `PictureBox` and a `UserControl` (measured from
  VB6, `tests/gui/gui-paint.vb6.txt`) comes while `AutoRedraw` is False and a
  part of the surface has to be painted again:
  - at the first display, after `Activate` and `GotFocus`; when it is shown
    again or restored; when it grows, after `Resize` (not when it shrinks or
    moves); when something that covered it goes away; for `InvalidateRect`. It
    waits for the program to return to the event loop, and comes once for all
    that waits.
  - before the statement ends, for `Refresh`, a new `Picture`, an `UpdateWindow`
    through `Declare`, and a `Shape`, `Image` or `Label` that is moved or sized.
    A `Line` that changes, and a control that is hidden or gets another color,
    are painted later.
  - not for `Cls`, `BackColor`, `ForeColor` or drawing.

  The part is erased first, and what the program drew there is gone; drawings
  elsewhere stay. With `ClipControls` True (the default) the handler may draw
  anywhere; with False its drawing is limited to the part. `Shape`, `Line`,
  `Image` and `Label` come over what `Paint` drew. A `UserControl` right on a
  surface is painted after it. The headless host raises `Paint` at the first
  display, when a surface is shown again or grows, and for what the program
  changes.

## Known limits

`DrawStyle` (dashes), hatch fill styles and `DrawMode` are not implemented yet.
A surface without a `Paint` handler keeps what was drawn on it, as with
`AutoRedraw = True`; VB6 loses it. While the user drags the border of a form,
`Resize` and `Paint` come when the button is let go, and while a message box is
open, when it closes. A `UserControl` is painted with its form only when the
form has a `Paint` handler too. VB6 raises `Paint` twice for a new `Width` of a
`Shape`; WFC once. A `Label` with text is a window in WFC: what the program draws
outside `Paint` does not cover it. The text host raises no `Paint`.

## Verification

`TC-MP0002-corpus-157-form-graphics` `-165-form-point-paintpicture` and
`-166-form-fill`; `TC-MP0010-gui-paint-native` and `-interpret` (the same
program compiled by VB6 wrote the expected file).
