// wfc-remote: the client of remote debugging as a program of its own, for
// machines without wfc (ADR-0017).
#include <cstdio>
#include <string>
#include <vector>

#include "client.hpp"
#include "wfc/version.hpp"

int main(const int argument_count, const char* const arguments[]) {
    const std::vector<std::string> given(arguments + 1,
                                         arguments + argument_count);
    if (given.empty() || given.front() == "--help" || given.front() == "-h") {
        std::printf("wfc-remote %s", wfc::remote::client_help());
        return given.empty() ? 2 : 0;
    }
    if (given.front() == "--version") {
        const std::string version(wfc::version);
        std::printf("wfc-remote %s\n", version.c_str());
        return 0;
    }
    return wfc::remote::client_command(given);
}
