# Control probe 12: much data and quick answers through Winsock

**Content type:** Reference evidence

`control-probe-7` and `control-probe-11` send little. This probe asks what
`SendData` and the events do with more bytes than Windows takes at once, what
happens when nobody reads, and what `Close` does with data that is on its way.
Its last group ends `Form_Load` and runs 200 answers from events alone. Only
the loopback address is used. The controls are made by `Controls.Add`, so the
project references no OCX and builds without elevation.

`capture/control-probe.txt` is the answer of Visual Basic 6 (37 lines, the same
in four runs) and `control-probe.txt.provenance.json` next to it records how it
was made. The command line may name one group (`close`).

```powershell
python -B scripts/run_vb6_probe.py --make evidence/reference/control-probe-12/ControlProbe12.vbp evidence/reference/control-probe-12/capture/control-probe.txt
```

The sources need CRLF line endings for Visual Basic 6 to read them.

## What it showed

- **SendData** returns at once, whatever the size, and raises nothing by itself.
- **SendProgress** comes for what Windows took since the last one, so several
  calls may share one. The parts add up to the bytes sent. The size of the parts
  of a large transfer changes from run to run, so the probe does not write it.
- **SendComplete** comes once, when nothing is left.
- **DataArrival** comes for at most 65536 new bytes at a time. Its argument is
  everything that waits, so without a reader it says 65536, 131072 and so on.
  `GetData` then gives all of it.
- **Close** right after `SendData` throws the data away: nothing arrives. After
  `SendComplete` everything arrives.

## Speed

Measured by hand on 2026-12-28, one run, with a version of this probe that
writes times. They depend on the computer, so no test checks them.

| Transfer | Visual Basic 6 | WFC (x64 release) |
| --- | --- | --- |
| 200 answers of 4 bytes, from events | 201 ms | 288 ms |
| 1,000,000 bytes as an array of bytes | 145 ms | 701 ms |

Before, WFC looked at its sockets every 25 ms; now Windows tells it when there
is something to do. What is left in the second line is not Winsock but the way
WFC copies arrays: 1,000,000 characters are read in 2 ms.

## Where WFC differs

`TC-MP0010-control-probe-12-interpret` and `-native` check every line but the
one in `known-differences.txt`: WFC still delivers what Windows had taken
before a `Close` right after `SendData`. The rest of a large transfer is lost,
as with the original.
