// `wfc debug --connect` and the program wfc-remote: the debugger on this
// machine, the program on another one that runs `wfc debug --listen`
// (ADR-0017). It needs neither Windows nor Wine.
#pragma once

#include <string>
#include <vector>

namespace wfc::remote {

// The command line (what follows `debug`); returns the exit code.
int client_command(const std::vector<std::string>& arguments);

// The options, for the help texts.
[[nodiscard]] const char* client_help();

}  // namespace wfc::remote
