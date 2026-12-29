# Control probe 11: the options, ports and arguments of Winsock

**Content type:** Reference evidence

`control-probe-7` has the data, events and errors of connected Winsock
controls. This probe asks for the rest, over the loopback address only: the
options of the sockets, `SocketHandle`, the values that ports take, `Bind`,
sockets that share a port, datagrams, calls at the wrong time or with wrong
arguments, and what a listener tells about its caller. The controls are made by
`Controls.Add` and answer through `ObjectEvent`, so the project references no
OCX and builds without elevation.

`capture/control-probe.txt` is the answer of Visual Basic 6 (199 lines;
the 189 of before 2026-12-29 were the same in four runs) and
`control-probe.txt.provenance.json` next to it records how it was made. The command line may name one group (`udp`); without one,
every group runs.

```powershell
python -B scripts/run_vb6_probe.py --make evidence/reference/control-probe-11/ControlProbe11.vbp evidence/reference/control-probe-11/capture/control-probe.txt
```

The sources need CRLF line endings for Visual Basic 6 to read them.

## What it showed

- **Options:** the sockets have the options of Windows. Only a datagram socket
  gets one, `SO_BROADCAST`. There is no `SO_REUSEADDR`, `SO_KEEPALIVE` or
  `TCP_NODELAY`.
- **SocketHandle** is -1 without a socket. It stays after an error (state 9)
  until `Close`, is -1 after a failed `Bind`, and for an accepted connection is
  its request id.
- **Ports:** outside 0 to 65535, `LocalPort` is error 380 and `RemotePort`
  40014. Text that is no number is 13 in a property and 40018 as an argument.
  `Connect` to port 0 is error 10049 and leaves state 1.
- **Addresses** may be short: `1` and `127.1` are numbers, `256.1.1.1` is a
  name. `RemoteHostIP` is empty until a TCP connection stands.
- **Bind** to an address of another computer is error 10049, to a name without
  an address 10014, to a port in use 10048. `LocalPort` is the port asked for
  even then. A port the system chose goes with `Close`.
- **Listen** is error 40026 for datagrams and 10037 in the states 4 and 6 to 9.
- **A TCP client** uses `LocalPort` as its own port.
- **Datagrams:** `Connect` gives state 1 and looks up no name. Sending to no
  host is error 10047; no bytes send nothing and need no host, open or closed;
  more than 65507 are error 10040.
- **Wrong numbers of arguments**, and writes to read-only properties, are error
  450.
- **A listener** tells the address and port of its caller, and keeps them.

`Connect` and `SendData` of a datagram control whose `LocalPort` is in use
answered 10048, 10013 or nothing in different runs, so the probe does not ask.

The original cannot be told to use only the loopback address, so Windows asks
about its firewall when the probe runs with Visual Basic 6 for the first time.
`run_vb6_probe.py` runs it from the same folder every time, so it asks once.

## Where WFC differs

`TC-MP0010-control-probe-11-interpret` and `-native` run on the loopback address
only (`WFC_LAN_ADDRESS`), so Windows does not ask. The 16 lines of
`loopback-differences.txt` need another address and are not checked there;
without the variable they are those of Visual Basic 6 too (checked by hand on
2026-12-28). The tests check every other line but the three of
`known-differences.txt`:

- After a datagram to a port where nobody listens, the original raises
  `DataArrival` with one byte, and `GetData` is error 10054. WFC raises
  nothing.
- A refused `GetData` (40018) leaves the Variant as it was; the original
  empties it.
