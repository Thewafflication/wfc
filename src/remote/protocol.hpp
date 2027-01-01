// What both sides of remote debugging agree on (ADR-0017). The messages are
// those of the Debug Adapter Protocol; the requests here come before it.
//
//   wfc/hello {protocol, token}      first when the server has a token
//   wfc/begin {}                     makes the private folder
//   wfc/file  {name, data, append}   writes base64 data to a file in it
//   wfc/open  {programs}             names the program: files that were sent,
//                                    or paths of the server's machine
//   wfc/run   {arguments}            the terminal debugger; then
//   wfc/input {text}, wfc/eof {}     what it reads (no answer), and `output`
//                                    events with what it writes
//
// Any other request starts the Debug Adapter Protocol (where wfc/eof says that
// no more requests come). After wfc/open the
// source paths in it are relative to the root of the files, with `/`.
// The event wfc/refused {message} says that the server is busy.
#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <string>

#include "../debugger/json.hpp"

namespace wfc::remote {

constexpr int kProtocol = 1;
constexpr std::size_t kMessageLimit = 8U * 1024U * 1024U;
constexpr std::size_t kHelloLimit = 4096;
constexpr std::size_t kFilePiece = 512U * 1024U;
constexpr std::size_t kFilesLimit = 256U * 1024U * 1024U;
constexpr std::size_t kFileCountLimit = 20000;
constexpr std::size_t kTokenLength = 16;  // the least

// Changes the path of every `source` in a message.
void map_sources(debugger::Json& message,
                 const std::function<std::string(const std::string&)>& change);

// The token: the first line of `file`, or WFC_DEBUG_TOKEN when `file` is
// empty (and then removed from the environment, so that a debugged program
// does not get it). Empty when there is none; false with `problem` set.
[[nodiscard]] bool read_token(const std::string& file, std::string& token,
                              std::string& problem);

// Compares without telling by the time it takes where the texts differ.
[[nodiscard]] bool same_token(const std::string& a, const std::string& b);

}  // namespace wfc::remote
