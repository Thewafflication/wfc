#include "socket.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <mutex>

#if defined(_WIN32) && !defined(__WINE__)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <winsock2.h>
#include <ws2tcpip.h>

#include <mstcpip.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#ifdef __WINE__
#include <dlfcn.h>
#endif
#endif

namespace wfc::remote {

namespace {

using namespace std::chrono_literals;

// The functions of the system's sockets.
namespace net {
#ifdef __WINE__
// In a Winelib program these names are linked to Wine's ws2_32, which takes
// its arguments as Windows does; this file calls the C library's.
template <typename Function>
Function* from_libc(const char* const name) {
    static void* const library = dlopen("libc.so.6", RTLD_LAZY);
    return reinterpret_cast<Function*>(dlsym(library, name));
}
#define WFC_LIBC(name) const auto name = from_libc<decltype(::name)>(#name)
WFC_LIBC(accept);
WFC_LIBC(bind);
WFC_LIBC(connect);
WFC_LIBC(freeaddrinfo);
WFC_LIBC(getaddrinfo);
WFC_LIBC(getnameinfo);
WFC_LIBC(getsockname);
WFC_LIBC(getsockopt);
WFC_LIBC(listen);
WFC_LIBC(recv);
WFC_LIBC(send);
WFC_LIBC(setsockopt);
WFC_LIBC(shutdown);
WFC_LIBC(socket);
#undef WFC_LIBC
#else
using ::accept;
using ::bind;
using ::connect;
using ::freeaddrinfo;
using ::getaddrinfo;
using ::getnameinfo;
using ::getsockname;
using ::getsockopt;
using ::listen;
using ::recv;
using ::send;
using ::setsockopt;
using ::shutdown;
using ::socket;
#endif
}  // namespace net

// A thread that waits looks this often whether another one ended the
// connection.
constexpr auto kSlice = 200ms;
constexpr auto kWriteTime = 60s;
constexpr auto kConnectTime = 15s;

#if defined(_WIN32) && !defined(__WINE__)

using Native = SOCKET;
using Length = int;
constexpr Native kNone = INVALID_SOCKET;

void start() {
    static std::once_flag once;
    std::call_once(once, [] {
        WSADATA data{};
        static_cast<void>(WSAStartup(MAKEWORD(2, 2), &data));
    });
}
int last_error() {
    return WSAGetLastError();
}
bool would_block(const int error) {
    return error == WSAEWOULDBLOCK || error == WSAEINPROGRESS;
}
bool interrupted(int) {
    return false;
}
void close_native(const Native handle) {
    closesocket(handle);
}
void unblock(const Native handle) {
    u_long on = 1;
    ioctlsocket(handle, FIONBIO, &on);
    SetHandleInformation(reinterpret_cast<HANDLE>(handle), HANDLE_FLAG_INHERIT,
                         0);
}
std::string error_text(const int error) {
    char text[256] = {};
    const DWORD length = FormatMessageA(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr,
        static_cast<DWORD>(error), 0, text, sizeof text, nullptr);
    std::string result(text, length);
    while (!result.empty() && (result.back() == '\r' || result.back() == '\n' ||
                               result.back() == ' ' || result.back() == '.')) {
        result.pop_back();
    }
    return result.empty() ? "error " + std::to_string(error) : result;
}
constexpr int kSendFlags = 0;
constexpr int kStopBoth = SD_BOTH;
constexpr int kStopSend = SD_SEND;

#else

using Native = int;
using Length = socklen_t;
constexpr Native kNone = -1;

void start() {}
int last_error() {
    return errno;
}
bool would_block(const int error) {
    return error == EAGAIN || error == EWOULDBLOCK || error == EINPROGRESS;
}
bool interrupted(const int error) {
    return error == EINTR;
}
void close_native(const Native handle) {
    ::close(handle);
}
void unblock(const Native handle) {
    fcntl(handle, F_SETFL, fcntl(handle, F_GETFL) | O_NONBLOCK);
    fcntl(handle, F_SETFD, FD_CLOEXEC);
}
std::string error_text(const int error) {
    return std::strerror(error);
}
#ifdef MSG_NOSIGNAL
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;
#endif
constexpr int kStopBoth = SHUT_RDWR;
constexpr int kStopSend = SHUT_WR;

#endif

Native native(const SocketHandle handle) {
    return static_cast<Native>(handle);
}

template <typename Value>
void set_option(const Native handle, const int level, const int name,
                const Value value) {
    static_cast<void>(net::setsockopt(handle, level, name,
                                      reinterpret_cast<const char*>(&value),
                                      static_cast<Length>(sizeof value)));
}

// Waits until the socket can be read (or written); false after the time.
bool ready(const Native handle, const bool write,
           const std::chrono::milliseconds time) {
#if defined(_WIN32) && !defined(__WINE__)
    // select() also reports a failed connect on every Windows version.
    fd_set wanted;
    fd_set failed;
    FD_ZERO(&wanted);
    FD_ZERO(&failed);
    FD_SET(handle, &wanted);
    FD_SET(handle, &failed);
    timeval limit{};
    limit.tv_sec = static_cast<long>(time.count() / 1000);
    limit.tv_usec = static_cast<long>(time.count() % 1000 * 1000);
    return select(0, write ? nullptr : &wanted, write ? &wanted : nullptr,
                  &failed, &limit) != 0;
#else
    pollfd item{};
    item.fd = handle;
    item.events = static_cast<short>(write ? POLLOUT : POLLIN);
    return ::poll(&item, 1, static_cast<int>(time.count())) != 0;
#endif
}

// A cable that is pulled out sends nothing: the system asks after 30 idle
// seconds whether the other side is still there.
void keep_alive(const Native handle) {
#if defined(_WIN32) && !defined(__WINE__)
    tcp_keepalive settings{};
    settings.onoff = 1;
    settings.keepalivetime = 30000;
    settings.keepaliveinterval = 5000;
    DWORD returned = 0;
    WSAIoctl(handle, SIO_KEEPALIVE_VALS, &settings, sizeof settings, nullptr, 0,
             &returned, nullptr, nullptr);
#else
    set_option(handle, SOL_SOCKET, SO_KEEPALIVE, 1);
#ifdef TCP_KEEPIDLE
    set_option(handle, IPPROTO_TCP, TCP_KEEPIDLE, 30);
#endif
#ifdef TCP_KEEPINTVL
    set_option(handle, IPPROTO_TCP, TCP_KEEPINTVL, 5);
    set_option(handle, IPPROTO_TCP, TCP_KEEPCNT, 6);
#endif
#endif
}

struct AddressList final {
    addrinfo* first{};
    AddressList() = default;
    AddressList(const AddressList&) = delete;
    AddressList& operator=(const AddressList&) = delete;
    ~AddressList() {
        if (first != nullptr) {
            net::freeaddrinfo(first);
        }
    }
};

bool look_up(const std::string& host, const std::string& port,
             const bool passive, AddressList& list, std::string& problem) {
    start();
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = passive ? AI_PASSIVE : 0;
    if (net::getaddrinfo(host.c_str(), port.c_str(), &hints, &list.first) !=
            0 ||
        list.first == nullptr) {
        problem = "no address found for '" + host + "'";
        return false;
    }
    return true;
}

bool is_loopback(const sockaddr* address) {
    std::array<unsigned char, 16> bytes{};
    if (address->sa_family == AF_INET) {
        const auto* v4 = reinterpret_cast<const sockaddr_in*>(address);
        std::memcpy(bytes.data(), &v4->sin_addr, 4);
        return bytes[0] == 127U;
    }
    if (address->sa_family == AF_INET6) {
        const auto* v6 = reinterpret_cast<const sockaddr_in6*>(address);
        std::memcpy(bytes.data(), &v6->sin6_addr, bytes.size());
        std::array<unsigned char, 16> loopback{};
        loopback[15] = 1;
        return bytes == loopback;
    }
    return false;
}

}  // namespace

Socket::Socket(const SocketHandle handle) : handle_(handle) {
    unblock(native(handle_));
    keep_alive(native(handle_));
    // Requests and answers are small and wait for each other.
    set_option(native(handle_), IPPROTO_TCP, TCP_NODELAY, 1);
}

Socket::~Socket() {
    close_native(native(handle_));
}

ReadStatus Socket::read(std::string& data, const Clock::time_point deadline) {
    char piece[16384];
    while (!shut_) {
        const auto count = net::recv(native(handle_), piece,
                                     static_cast<int>(sizeof piece), 0);
        if (count > 0) {
            data.append(piece, static_cast<std::size_t>(count));
            return ReadStatus::data;
        }
        if (count == 0) {
            return ReadStatus::closed;
        }
        const int error = last_error();
        if (interrupted(error)) {
            continue;
        }
        if (!would_block(error)) {
            return ReadStatus::closed;
        }
        const auto now = Clock::now();
        if (now >= deadline) {
            return ReadStatus::timeout;
        }
        auto wait = kSlice;
        if (deadline - now < wait) {
            wait = std::chrono::ceil<std::chrono::milliseconds>(deadline - now);
        }
        static_cast<void>(ready(native(handle_), false, wait));
    }
    return ReadStatus::closed;
}

bool Socket::write(std::string_view data) {
    auto limit = Clock::now() + kWriteTime;
    while (!data.empty()) {
        if (shut_) {
            return false;
        }
        const auto piece = std::min<std::size_t>(data.size(), 65536U);
        const auto count = net::send(native(handle_), data.data(),
                                     static_cast<int>(piece), kSendFlags);
        if (count > 0) {
            data.remove_prefix(static_cast<std::size_t>(count));
            limit = Clock::now() + kWriteTime;
            continue;
        }
        const int error = last_error();
        if (interrupted(error)) {
            continue;
        }
        if (!would_block(error) || Clock::now() >= limit) {
            shut();
            return false;
        }
        static_cast<void>(ready(native(handle_), true, kSlice));
    }
    return true;
}

void Socket::shut() {
    if (!shut_.exchange(true)) {
        net::shutdown(native(handle_), kStopBoth);
    }
}

void Socket::finish() {
    if (shut_) {
        return;
    }
    net::shutdown(native(handle_), kStopSend);
    const auto deadline = Clock::now() + 1s;
    std::string ignored;
    while (read(ignored, deadline) == ReadStatus::data) {
        ignored.clear();
    }
    shut();
}

bool parse_endpoint(const std::string_view text,
                    const std::string& default_host, std::string& host,
                    std::string& port, std::string& problem) {
    auto port_text = text;
    host = default_host;
    if (!text.empty() && text.front() == '[') {
        const auto end = text.find("]:");
        if (end == std::string_view::npos) {
            problem = "write an IPv6 address as [address]:port";
            return false;
        }
        host = text.substr(1, end - 1U);
        port_text = text.substr(end + 2U);
    } else if (const auto colon = text.rfind(':');
               colon != std::string_view::npos) {
        host = text.substr(0, colon);
        port_text = text.substr(colon + 1U);
        if (host.find(':') != std::string::npos) {
            problem = "write an IPv6 address as [address]:port";
            return false;
        }
    }
    const bool digits =
        !port_text.empty() && port_text.size() <= 5U &&
        std::all_of(port_text.begin(), port_text.end(),
                    [](const char ch) { return ch >= '0' && ch <= '9'; });
    port = port_text;
    if (!digits || std::stoi(port) > 65535) {
        problem = "'" + port + "' is not a port";
        return false;
    }
    if (host.empty()) {
        problem = "'" + std::string(text) + "' names no address";
        return false;
    }
    return true;
}

std::unique_ptr<Socket> connect_to(const std::string& host,
                                   const std::string& port,
                                   std::string& problem) {
    AddressList list;
    if (!look_up(host, port, false, list, problem)) {
        return nullptr;
    }
    for (const auto* item = list.first; item != nullptr; item = item->ai_next) {
        const Native handle =
            net::socket(item->ai_family, item->ai_socktype, item->ai_protocol);
        if (handle == kNone) {
            problem = error_text(last_error());
            continue;
        }
        auto result = std::make_unique<Socket>(
            static_cast<SocketHandle>(handle));  // not blocking from here on
        int error = 0;
        if (net::connect(handle, item->ai_addr,
                         static_cast<Length>(item->ai_addrlen)) != 0) {
            error = last_error();
            if (would_block(error)) {
                error = 0;
                if (!ready(handle, true, kConnectTime)) {
                    problem = "no answer from " + host + ":" + port;
                    continue;
                }
                Length size = sizeof error;
                static_cast<void>(
                    net::getsockopt(handle, SOL_SOCKET, SO_ERROR,
                                    reinterpret_cast<char*>(&error), &size));
            }
        }
        if (error == 0) {
            return result;
        }
        problem = error_text(error);
    }
    problem = "cannot connect to " + host + ":" + port + ": " + problem;
    return nullptr;
}

Listener::~Listener() {
    if (handle_ != -1) {
        close_native(native(handle_));
    }
}

bool Listener::resolve(const std::string& host, const std::string& port,
                       std::string& problem) {
    AddressList list;
    if (!look_up(host, port, true, list, problem)) {
        return false;
    }
    storage_.assign(reinterpret_cast<const char*>(list.first->ai_addr),
                    static_cast<std::size_t>(list.first->ai_addrlen));
    family_ = list.first->ai_family;
    loopback_ = is_loopback(list.first->ai_addr);
    return true;
}

bool Listener::listen(std::string& problem) {
    const Native handle = net::socket(family_, SOCK_STREAM, IPPROTO_TCP);
    if (handle == kNone) {
        problem = error_text(last_error());
        return false;
    }
    handle_ = static_cast<SocketHandle>(handle);
    unblock(handle);
#if defined(_WIN32) && !defined(__WINE__)
    // No other program may take over the port while this one has it.
    set_option(handle, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, 1);
#else
    set_option(handle, SOL_SOCKET, SO_REUSEADDR, 1);
#endif
    if (family_ == AF_INET6) {
        set_option(handle, IPPROTO_IPV6, IPV6_V6ONLY, 1);
    }
    if (net::bind(handle, reinterpret_cast<const sockaddr*>(storage_.data()),
                  static_cast<Length>(storage_.size())) != 0 ||
        net::listen(handle, 4) != 0) {
        problem = error_text(last_error());
        return false;
    }
    return true;
}

std::string Listener::address() const {
    sockaddr_storage bound{};
    Length size = sizeof bound;
    char host[NI_MAXHOST] = {};
    char port[NI_MAXSERV] = {};
    if (net::getsockname(native(handle_), reinterpret_cast<sockaddr*>(&bound),
                         &size) != 0 ||
        net::getnameinfo(reinterpret_cast<const sockaddr*>(&bound), size, host,
                         sizeof host, port, sizeof port,
                         NI_NUMERICHOST | NI_NUMERICSERV) != 0) {
        return {};
    }
    const std::string text = host;
    return (family_ == AF_INET6 ? "[" + text + "]" : text) + ":" + port;
}

std::unique_ptr<Socket> Listener::accept(
    const std::chrono::milliseconds timeout) {
    if (!ready(native(handle_), false, timeout)) {
        return nullptr;
    }
    const Native client = net::accept(native(handle_), nullptr, nullptr);
    return client == kNone
               ? nullptr
               : std::make_unique<Socket>(static_cast<SocketHandle>(client));
}

}  // namespace wfc::remote
