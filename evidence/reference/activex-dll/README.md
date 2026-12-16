# An ActiveX DLL made by Visual Basic 6

What a C++ program sees of the test DLL (`tests/fixtures/activex/shop`,
ADR-0015) when Visual Basic 6 SP6 compiled it, recorded on Windows 11.

- `dll_client.vb6.txt`: the output of `tests/activex/dll_client.cpp`, built
  for x86, with the DLL that `VB6.EXE /make Shop.vbp` wrote. `<folder>` stands
  for the folder of the DLL.
- `Shop.tlb`: the type library inside that DLL (its resource `TYPELIB` 1).
  `TC-REQ0323-dll-compatible` builds the project with it as the
  `CompatibleEXE32` and expects the same class ids.

WFC's DLL prints the same (`tests/activex/dll_client.txt`) but for one line:
the help context of an error that another program raised without one is 0
(Visual Basic 6: 1000440).

The client's `--thread` and `--deep` end the process with the DLL of Visual
Basic 6 (an access violation); WFC's answers with an error.
