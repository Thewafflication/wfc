# Control probe 10: the clips and clicks of Animation

**Content type:** Reference evidence

`control-probe-2` compares the properties of an Animation one by one. This
probe opens eleven kinds of files, plays a clip with many arguments, stops and
closes it, sets `AutoPlay`, `BackColor` and the size, and clicks. The control
is made by `Controls.Add` and answers through `ObjectEvent`, so the project
references no OCX and builds without elevation.

`make_clips.py` writes the files of `clips/`. Every frame of a clip has a color
of its own, so the probe reads from the window which frame the control shows.
The mouse is window messages to the control of the probe itself, and its form
stays on top of other windows while it runs.

`capture/control-probe.txt` is the answer of Visual Basic 6 (131 lines) and
`control-probe.txt.provenance.json` next to it records how it was made.

```powershell
python -B scripts/run_vb6_probe.py --make evidence/reference/control-probe-10/ControlProbe10.vbp evidence/reference/control-probe-10/capture/control-probe.txt
```

The sources need CRLF line endings for Visual Basic 6 to read them.

## What it showed

- **Errors:**

  | Error | When |
  | --- | --- |
  | 13 | an argument of `Play` is Null or no number |
  | 52 | `Open` without a name |
  | 53 | `Open` of a file that does not exist, or of a folder |
  | 380 | a repeat or an end frame below -1, a start frame below 0 |
  | 35752 | `Open` of a file that is no clip the control can show |
  | 35755 | `Play` without a clip |
  | 35759 | `Stop` while `AutoPlay` is True |

- **Clips** are uncompressed or run-length encoded. One with sound plays
  without it; one with another compression is error 35752.
- **Open** lets go of the clip before, even when the new one does not open.
- **Play** rounds its numbers. An Empty argument is 0, not left out: a repeat of
  0 shows the first frame and stops. A frame after the last is the last, and
  only 16 bits of a frame number count.
- **AutoPlay** acts when it changes: True plays from the first frame, False goes
  back to it and stops. The same value again does nothing.
- **The size** of the window becomes that of the clip when one is opened; `Width`
  and `Height` stay. A new size applies to the window again.
- **BackColor** shows around the clip from the next `Open` on.
- **Enabled** False does not stop a clip, but the mouse does nothing.
- **Every button clicks**: `MouseDown`, `MouseUp`, `Click`. The second press of a
  double click raises `DblClick` alone. `ObjectEvent` gives the position in
  pixels.

## Where WFC differs

`TC-MP0010-control-probe-10-interpret` and `-native` check every line but the
eight in `known-differences.txt`. They have one cause: the first time a clip is
closed, the window of the original shrinks to nothing, so the form shows in its
place. After later closes it keeps the size of the clip and shows its
`BackColor`. WFC always does the latter.

The probe does not cover `Center` and `BackStyle`, which only the form designer
can set, and dragging.
