# An ActiveX control made by Visual Basic 6

What a container written in C++ sees of the test control
(`tests/fixtures/activex/control`, `REQ-0328`) when Visual Basic 6 SP6
compiled it, recorded on Windows 11.

`ocx_client.vb6.txt` is the output of `tests/activex/ocx_client.cpp`, built for
x86, with the control that `VB6.EXE /make Gadgets.vbp` wrote, used through a
manifest. Lines with `>` come from the control (its events), lines with
`site:` from the container, and `event:` are the events the control raises.

WFC's control prints the same (`tests/activex/ocx_client.txt`) but for these:

- the order of the types in the type library, and the dispatch ids of the
  members without a `VB_UserMemId`;
- `IDataObject`, `ISpecifyPropertyPages`, `IPerPropertyBrowsing` and
  `IQuickActivate`, which WFC's control does not have, and
  `IProvideClassInfo2`, which it has;
- the extent before the container gave one: 0x0 in Visual Basic 6, the size
  the control was designed with in WFC;
- a Paint that `PrintWindow` asks for: inside the call in Visual Basic 6, at
  the next message or call in WFC (as often, and with the same picture);
- in the ATL window: Visual Basic 6 paints twice before `Show` and once more
  when the frame goes, WFC once after `Show`.
