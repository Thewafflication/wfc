# REQ-0330 — Debugging a program on another machine

**Content type:** Project requirement

**Status:** Implemented (client on Windows and Linux; programs on Windows, and
interpreted ones on Linux x64)

**Milestone:** MP-0010 — Distribution, Libraries and Command Line

**Source:** The owner's request for debugging across architectures and
operating systems (2026-12-31);
[ADR-0017](../../architecture/adr-0017-remote-debugging.md).

## Requirement

- **Server.** `wfc debug --listen [ADDRESS:]PORT [--token-file FILE] [--once]`
  shall let one client at a time debug programs on its machine, interpreted
  and compiled, and refuse a second one with a reason. Port 0 takes a free
  port; the first line of output says the address.
- **Address.** Without an address only the loopback address is bound. Any
  other needs a token (`--token-file` or `WFC_DEBUG_TOKEN`, 16 characters or
  more); without one the server does not start.
- **Client.** `wfc debug --connect HOST:PORT [options] PROJECT`, and
  `wfc-remote` with the same options, shall debug the project there with the
  commands of `wfc debug`, or serve the Debug Adapter Protocol with `--dap`.
  The exit code is the program's. VS Code (`connect` in `launch.json`) and WFC
  Editor (**Debug > On Another Machine**) use them.
- **Files.** The client sends the project file, its members, their binary
  files, the resource file and what `--send` names. The server writes them
  into a private folder and nowhere else, and removes it after the session.
  `--remote-program PATH` runs a file of the server's machine instead.
- **Places.** Breakpoints and stack frames name the files of the client's
  machine, whichever systems the two machines have.
- **Running programs.** Pause, breakpoints and disconnect work while the
  program runs. When the client disconnects or its connection drops, the
  program ends within seconds, also when it does not react.
- **Linux.** The client shall build and run on Linux x64 and ARM64 without
  Wine. The released one shall need nothing newer than glibc 2.28, and not the
  C++ library of the system.

## Verification

`TC-ADR0017-remote-unit` (file names, framing, an HTTP request, the token, the
second client, the private folder, a dropped connection, a program that does
not react or crashes; with a stand-in for WFC, also on Linux),
`TC-ADR0017-remote-*` (every case of `tests/debugger` through a server, with
the transcript of the local run), `TC-ADR0017-remote-running-*` (pause, a new
breakpoint, disconnect and a dropped connection of a program that never ends,
and its output while it runs, interpreted and as machine code),
`TC-EDITOR-editor-remote` (WFC Editor), `adapter.test.js` (the command VS Code starts).
