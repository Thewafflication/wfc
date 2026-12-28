#ifndef WFC_CONSOLE_HOST_HPP
#define WFC_CONSOLE_HOST_HPP

#include <string>
#include <vector>

namespace wfc {

// `wfc console-host --in <pipe> --out <pipe> --size <columns>x<rows>
// [--folder <folder>] --command <command line>`: runs a shell in a pseudo
// console for WFC Editor (REQ-0324). What the console shows goes to `--out` as
// it is, with its escape sequences. `--in` brings lines:
//   i <hex>             keys and text for the shell, as UTF-8 bytes
//   r <columns> <rows>  the console has another size
// The shell and all it started end when `--in` closes or this process ends.
// Exits with the shell's code; 2 for wrong arguments, 3 when Windows has no
// pseudo consoles (before Windows 10 version 1809) or the shell cannot start.
[[nodiscard]] int run_console_host(const std::vector<std::string>& arguments);

}  // namespace wfc

#endif
