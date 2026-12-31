#pragma once

// The few names of the Microsoft C runtime that wfc uses, for a build without
// it. glibc has no text mode: a stream is always binary. (The Winelib build
// has them in winelib_compat.hpp.)

#if !defined(_WIN32)
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifndef _O_BINARY
#define _O_BINARY 0
#endif

inline int _fileno(std::FILE* file) {
    return fileno(file);
}
inline int _isatty(const int handle) {
    return isatty(handle);
}
inline int _setmode(int, const int mode) {
    return mode;
}

// A copy of an environment variable for std::free; null when it is not set.
inline int _dupenv_s(char** buffer, std::size_t* length, const char* name) {
    const char* const value = std::getenv(name);
    *buffer = value != nullptr ? strdup(value) : nullptr;
    if (length != nullptr) {
        *length = *buffer != nullptr ? std::strlen(*buffer) + 1U : 0U;
    }
    return 0;
}
#endif
