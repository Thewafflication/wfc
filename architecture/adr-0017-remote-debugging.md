# ADR-0017: Remote Debugging

**Content type:** Architecture decision record

**Status:** Accepted by the owner (2026-12-31); steps 1 to 4 implemented
(`REQ-0330`)

**Date:** 2026-12-31

## Context

The owner asked for debugging across processors and systems: a Linux ARM64
machine that debugs a program on Windows x86, for example. The debugger of
ADR-0013 has two front ends on standard input and output, the Debug Adapter
Protocol (DAP) and the terminal commands, and runs inside the process of the
program. What depends on the machine (breakpoint instructions, unwinding, the
layout of values) is therefore always on the program's side, and what crosses
to the front end is text.

## Decision

1. **The debugger stays with the program; only messages travel.** No second
   debugger of machine code is written for the client, and a client of one
   architecture debugs a program of any other.
2. **A server that starts an ordinary `wfc debug`.** `wfc debug --listen
   [ADDRESS:]PORT` accepts one client at a time and starts a process of its
   own for its program, with the streams on pipes. The server ends that process
   when the client disconnects or its connection drops, whatever the program
   does then, and a crash of the program does not touch the server.
3. **The messages are DAP's framing and requests.** A few requests of WFC's own
   come first (`src/remote/protocol.hpp`): a greeting with the token, the files
   of the project, the program. A client of the plain protocol works too, with
   a program that is on the server's machine.
4. **The terminal debugger is carried as text.** The commands go to the `wfc
   debug` of the server and its output comes back, so there is one
   implementation of the commands, and front ends that read this text (WFC
   Editor) work with a remote program. This departs from "only DAP crosses",
   which would have needed a second terminal debugger written over DAP.
5. **The client sends the project.** The members a project file names, the
   `.frx` files of its forms, its resource file and what `--send` names go
   into a private folder, which is removed after the session. Or
   `--remote-program` names a file that is there already.
6. **Paths on the wire are relative, with `/`.** Each side joins them to its
   own folder, so that neither knows the path rules of the other's system.
   The root is the folder that holds every file, since projects name files
   beside their own folder (`..\Common\Shared.bas`).
7. **The client is standard C++ and sockets** (`src/remote`): part of `wfc`,
   and the program `wfc-remote` for machines without it. It builds alone with
   any C++20 compiler and needs no Wine. The Winsock control's socket layer
   (`wfc-mswinsck`) is not used: it has no POSIX half, only IPv4, and the
   control's own rules.

## Security

Whoever may use the port can run programs as the user of the server.

- The server listens on the loopback address unless told otherwise. It refuses
  any other address without a token of 16 characters or more, which comes from
  a file or `WFC_DEBUG_TOKEN`, not from the command line, and is removed from
  the environment of the debugged program. It is compared in constant time and
  never printed; a wrong one costs a second.
- The connection is not encrypted, and the token crosses it as it is. Between
  machines an SSH tunnel to the loopback address is the documented way. WFC
  has no cryptography of its own and changes no firewall rule.
- On the loopback address other users of the same machine can connect; a
  token keeps them out there too.
- Web pages can send requests to the loopback address. The server accepts no
  header but the protocol's, so an HTTP request ends the connection before its
  body is looked at.
- The greeting has 10 seconds and 4 KB, a message 8 MB, the files 256 MB and
  20,000 in number.
- A file name must be relative and mean the same on every system: no `..`,
  drive, stream, backslash or device name, and no dot or space at the end.

## Considered Options

- **A debugger of machine code on the client that reads the remote process**
  (as gdbserver does). Rejected: one per architecture and system, for what the
  debugger in the process already does.
- **The server serves the program in its own process.** Rejected: a program
  that hangs, crashes or ends would take the server along.
- **TLS in WFC.** Rejected: certificates to manage and a library to ship, for
  what SSH gives.
- **The extension of VS Code connects by itself in JavaScript.** Rejected: a
  second client to keep in step.

## Consequences

- A program that is running already cannot be attached to: the debugger is in
  the program's process from its start.
- What the program writes into its folder is lost when the session ends.
- The controls and DLLs a project refers to must be on the server's machine.
- While a program runs, a debugger of the terminal has no pause command, as
  locally; DAP has.

## What Is Verified

- Every case of `tests/debugger` gives the same transcript through a server
  and a client on the loopback address as without them, interpreted and
  compiled (`TC-ADR0017-remote-*`); GitHub Actions runs them on x86, x64 and
  ARM64 Windows, and with an x64 client and an x86 server.
- The client on Linux x64 without Wine, with the server on Windows x64: the
  same cases by hand (WSL, 2026-12-31).
- A program that runs on Linux x64, in the Winelib build of `wfc` as the
  server: the terminal cases, interpreted (WSL, 2026-12-31; also in GitHub
  Actions).
- The unit tests of the client and server, without WFC, on Windows and Linux
  (x64 and ARM64 in GitHub Actions). `scripts/build-wfc-remote.sh` builds the
  released client there and fails when it needs more than glibc 2.28. That
  client passed them on Debian 10 and 12, Ubuntu 20.04 and 22.04, Rocky Linux
  8 and Fedora, x64 and ARM64, and on Amazon Linux 2023 x64 (2027-01-01).
- Programs on Linux x64 and ARM64, in the `wfc` without Wine: every case of
  `tests/debugger`, interpreted and compiled, in the terminal and through DAP
  (`tests/linux`, in GitHub Actions).

Does not work: `--native` in the Winelib build of `wfc`, which refuses it. The
`wfc` without Wine debugs compiled programs.

Not verified: the client on macOS; two physical machines.

## References

- [ADR-0013: Debugging](adr-0013-debugger.md)
- [REQ-0330](../requirements/language/req-0330-remote-debugging.md)
