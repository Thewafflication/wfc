// `wfc debug --listen`: lets one debugger client at a time run programs on
// this machine (ADR-0017). Each program runs in a process of its own, an
// ordinary `wfc debug`, whose streams this one connects to the client.
#pragma once

#include <atomic>
#include <iosfwd>
#include <string>
#include <vector>

namespace wfc::remote {

struct ServerOptions final {
    std::string host{"127.0.0.1"};
    std::string port;
    std::string token;
    bool once{};  // ends after one session
    // How to start wfc.
    std::vector<std::string> command;
};

// Serves until `stop`; returns the exit code. Says on `out` where it listens.
int serve(const ServerOptions& options, const std::atomic<bool>& stop,
          std::ostream& out, std::ostream& err);

// The command line of `wfc debug --listen ...` (what follows `debug`), until
// Ctrl+C.
int server_command(const std::vector<std::string>& arguments,
                   const std::vector<std::string>& command);

}  // namespace wfc::remote
