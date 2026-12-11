# Picture probe

**Content type:** Reference evidence

What `Format` answers for pictures of every kind (numbers, dates, text,
sections, literals, exponents, characters with no meaning) and values of every
type, and what `Left`, `Right` and `Mid` answer for operands of every kind:
14,405 calls, most of them made at random, listed in `calls.txt`.

`capture/picture-probe.txt` is the answer of Visual Basic 6, one line per call
(`<line> <TypeName> [<text>]`, `Null` or `error <n>`), and
`picture-probe.txt.provenance.json` next to it records how it was made: VB6.EXE
6.00.8176 compiled the project with `/make` and the program ran under
MSVBVM60.DLL 6.00.9848 on Windows 10.0.26100, locale en-US, on 2026-12-11.
`scripts/vb6_probe_record.py` checks that the file is the one recorded.

`known-differences.txt` lists the calls WFC answers differently, with the
reasons. The rules that came out of the probe are in REQ-0318.

To measure again (no elevation needed):

```powershell
pwsh -NoProfile -File scripts/New-PictureProbe.ps1
python -B scripts/run_vb6_probe.py --make evidence/reference/picture-probe/PictureProbe.vbp evidence/reference/picture-probe/capture/picture-probe.txt
```

The generated project files are not committed.
