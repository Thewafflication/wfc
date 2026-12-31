#include "stream.hpp"

#include <cstdio>

#if defined(_WIN32) && !defined(__WINE__)
#include <fcntl.h>
#include <io.h>
#else
#include <unistd.h>
#include <cerrno>
#endif

namespace wfc::remote {

StandardStream::StandardStream([[maybe_unused]] const bool binary) {
#if defined(_WIN32) && !defined(__WINE__)
    if (!binary) {
        return;
    }
    static_cast<void>(_setmode(_fileno(stdin), _O_BINARY));
    static_cast<void>(_setmode(_fileno(stdout), _O_BINARY));
#endif
}

ReadStatus StandardStream::read(std::string& data, Clock::time_point) {
    char piece[4096];
#if defined(_WIN32) && !defined(__WINE__)
    const auto count = _read(_fileno(stdin), piece, sizeof piece);
#else
    ssize_t count = 0;
    do {
        count = ::read(STDIN_FILENO, piece, sizeof piece);
    } while (count < 0 && errno == EINTR);
#endif
    if (count <= 0) {
        return ReadStatus::closed;
    }
    data.append(piece, static_cast<std::size_t>(count));
    return ReadStatus::data;
}

bool StandardStream::write(const std::string_view data) {
    return std::fwrite(data.data(), 1, data.size(), stdout) == data.size() &&
           std::fflush(stdout) == 0;
}

}  // namespace wfc::remote
