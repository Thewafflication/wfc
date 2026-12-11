# OLE drag and drop under Visual Basic 6

What VB6 SP6 programs did with real OLE drags (REQ-0114), recorded on Windows
11. Each `.vb6.txt` is the event log of the form next to it.

- `manual.frm`: `OLEDropMode` and `OLEDragMode` manual; every format, effect and
  late data. The form moves the pointer and presses the button itself; lines
  that repeat while the pointer rests are left out.
- `automatic.frm`: automatic text and picture targets and sources, Ctrl, Shift,
  Esc, windowless controls, and crossing from one control to another.
- `process-source.frm` and `process-target.frm`: two programs; a driver dragged
  from one to the other with the mouse: text, late text, files and a bitmap.
  (Save the source in Windows-1252 before building it.)

WFC ran the same forms in a real window, interpreted and compiled, and the two
programs were paired with their VB6 builds in both directions. The logs agree
except for the differences listed in `REQ-0114`. `Corpus 272-ole-drag` repeats
the sequences without a window.
