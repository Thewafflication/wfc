# Control probe 7: the data, events and errors of Winsock

**Content type:** Reference evidence

`control-probe-4` compares the properties of an unconnected Winsock control.
This probe uses connected ones, over the loopback address only: what
`SendData` writes for each type, what `GetData` and `PeekData` give, the
events and their order, the errors, and datagrams. The controls are made by
`Controls.Add` and answer through `ObjectEvent`, so the project references no
OCX and builds without elevation.

`capture/control-probe.txt` is the answer of Visual Basic 6 and
`control-probe.txt.provenance.json` next to it records how it was made. The
command line may name one group (`send`); without one, every group runs.

```powershell
python -B scripts/run_vb6_probe.py --make evidence/reference/control-probe-7/ControlProbe7.vbp evidence/reference/control-probe-7/capture/control-probe.txt
```

The sources need CRLF line endings for Visual Basic 6 to read them.

## What it showed

- **SendData** takes a String (its ANSI characters), an array of bytes (the
  first dimension only), the numeric types, Date, Boolean, an Error and Null
  (no bytes). Other arrays, Decimal and Empty are error 40018.
- **GetData** takes the type of a declared variable whatever type the call
  names; for a Variant the named type, else the type it holds, and for an
  empty one an array of bytes. A value needs all its bytes: with fewer, it is
  zero and the bytes stay. `maxLen` 0 reads nothing, below 0 is error 10014.
- **After the peer has closed** (state 8), and on a closed control, reading is
  error 40006, also when `BytesReceived` is not 0.
- **SendProgress and SendComplete** come after `SendData` has returned, one
  pair for everything that was sent meanwhile, and not for datagrams or for
  no bytes.
- **A listener** raises `ConnectionRequest` before the other end raises
  `Connect`. `Listen` on a listening control does nothing.
- **Connect to a name** puts the control in state 4 until the address is
  found; a dotted address gives state 6 at once.
- **Error** gives `Scode` as &H800A0000 plus the number and `CancelDisplay`
  as True.
- **Datagrams**: what the handler of `DataArrival` does not read is lost, and
  reading a part is error 10040. `GetData` without a datagram leaves the
  variable as it was.

A String *variable* passed to `SendData` of a late-bound control makes
MSWINSCK.OCX send the memory of the pointer. The probe passes values, as
programs with a control on the form do.

## Where WFC differs

`TC-MP0010-control-probe-7-interpret` and `-native` check every line but those
of `known-differences.txt`:

- A refused `GetData` (40018, 10014) leaves the Variant as it was; the
  original gives it an empty value of the refused type.
- An Error made of raw bytes prints its number instead of 0.
- Data sent just before `Close` arrives. The original drops it.
- `Source` of the Error event is `Winsock`, not the path of the OCX.
- Compiled programs only: `GetData` into a String variable while the call
  names the byte array type is error 13, and a `GetData` that fails (10040)
  does not hand back the part it read.
