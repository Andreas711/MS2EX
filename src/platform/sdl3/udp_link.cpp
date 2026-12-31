#include "udp_link.h"

#ifdef _WIN32
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mswsock.h>
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <charconv>
#include <cstring>

namespace mslug2::platform {

namespace {

#ifdef _WIN32
using Length = int;
using Socket = SOCKET;
constexpr std::uintptr_t kNone = static_cast<std::uintptr_t>(INVALID_SOCKET);
int last_error() { return WSAGetLastError(); }
bool nothing_there(int error) { return error == WSAEWOULDBLOCK; }
void close_socket(std::uintptr_t socket) { closesocket(static_cast<Socket>(socket)); }
bool never_wait(std::uintptr_t socket) {
    u_long on = 1;
    // Without this a machine that does not listen (yet) makes the next receive fail.
    BOOL off = FALSE;
    DWORD ignored = 0;
    (void)WSAIoctl(static_cast<Socket>(socket), SIO_UDP_CONNRESET, &off, sizeof off, nullptr, 0, &ignored, nullptr, nullptr);
    return ioctlsocket(static_cast<Socket>(socket), FIONBIO, &on) == 0;
}
#else
using Length = socklen_t;
using Socket = int;
constexpr std::uintptr_t kNone = static_cast<std::uintptr_t>(-1);
int last_error() { return errno; }
bool nothing_there(int error) { return error == EAGAIN || error == EWOULDBLOCK; }
void close_socket(std::uintptr_t socket) { ::close(static_cast<Socket>(socket)); }
bool never_wait(std::uintptr_t socket) {
    const int flags = fcntl(static_cast<Socket>(socket), F_GETFL, 0);
    return flags >= 0 && fcntl(static_cast<Socket>(socket), F_SETFL, flags | O_NONBLOCK) == 0;
}
#endif

template <typename Address>
sockaddr* as_sockaddr(Address& address) { return reinterpret_cast<sockaddr*>(address.bytes.data()); }
template <typename Address>
const sockaddr* as_sockaddr(const Address& address) { return reinterpret_cast<const sockaddr*>(address.bytes.data()); }

}  // namespace

bool split_address(const std::string& text, std::string& name, std::uint16_t& port) {
    std::string digits;
    if (text.starts_with('[')) {
        const auto end = text.find(']');
        if (end == std::string::npos) return false;
        name = text.substr(1U, end - 1U);
        if (end + 1U < text.size()) {
            if (text[end + 1U] != ':') return false;
            digits = text.substr(end + 2U);
            if (digits.empty()) return false;
        }
    } else if (const auto colon = text.find(':'); colon != std::string::npos && text.find(':', colon + 1U) == std::string::npos) {
        name = text.substr(0U, colon);
        digits = text.substr(colon + 1U);
        if (digits.empty()) return false;
    } else {
        name = text;        // a name, or IPv6 without a port
    }
    if (digits.empty()) return true;
    unsigned number = 0U;
    const auto [end, code] = std::from_chars(digits.data(), digits.data() + digits.size(), number);
    if (code != std::errc{} || end != digits.data() + digits.size() || number == 0U || number > 65535U) return false;
    port = static_cast<std::uint16_t>(number);
    return true;
}

UdpLink::UdpLink() : socket_(kNone) {
#ifdef _WIN32
    WSADATA data;
    started_ = WSAStartup(MAKEWORD(2, 2), &data) == 0;
#else
    started_ = true;
#endif
}

UdpLink::~UdpLink() {
    close();
#ifdef _WIN32
    if (started_) WSACleanup();
#endif
}

void UdpLink::close() {
    if (socket_ != kNone) close_socket(socket_);
    socket_ = kNone;
    accepted_ = false;
    peer_ = {};
}

bool UdpLink::find(const std::string& name, std::uint16_t port, bool own, Address& out) {
    addrinfo hints{};
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_flags = own ? AI_PASSIVE : 0;
    addrinfo* found = nullptr;
    if (!started_ || getaddrinfo(name.empty() ? nullptr : name.c_str(), std::to_string(port).c_str(), &hints, &found) != 0 || found == nullptr) {
        error_ = "there is no machine \"" + name + '"';
        return false;
    }
    const bool fits = found->ai_addrlen <= out.bytes.size();
    if (fits) {
        std::memcpy(out.bytes.data(), found->ai_addr, found->ai_addrlen);
        out.size = static_cast<int>(found->ai_addrlen);
    }
    freeaddrinfo(found);
    return fits;
}

bool UdpLink::open(const Address& local) {
    const int family = as_sockaddr(local)->sa_family;
    const auto made = ::socket(family, SOCK_DGRAM, IPPROTO_UDP);
    socket_ = static_cast<std::uintptr_t>(made);
    if (socket_ == kNone) return false;
    if (family == AF_INET6) {       // IPv4, too
        const int off = 0;
        (void)setsockopt(made, IPPROTO_IPV6, IPV6_V6ONLY, reinterpret_cast<const char*>(&off), sizeof off);
    }
    if (::bind(made, as_sockaddr(local), static_cast<Length>(local.size)) != 0 || !never_wait(socket_)) {
        error_ = "network error " + std::to_string(last_error());
        close();
        return false;
    }
    return true;
}

bool UdpLink::host(const std::string& where) {
    close();
    std::string name;
    port_ = kPort;
    // A number alone is a port.
    const bool only_port = !where.empty() && std::all_of(where.begin(), where.end(), [](char c) { return c >= '0' && c <= '9'; });
    if (!split_address(only_port ? ":" + where : where, name, port_)) {
        error_ = "\"" + where + "\" is no port";
        return false;
    }
    Address local;
    if (!name.empty()) {
        if (find(name, port_, true, local) && open(local)) return true;
    } else {
        sockaddr_in6 any6{};
        any6.sin6_family = AF_INET6;
        any6.sin6_port = htons(port_);
        std::memcpy(local.bytes.data(), &any6, sizeof any6);
        local.size = sizeof any6;
        if (open(local)) return true;
        sockaddr_in any{};
        any.sin_family = AF_INET;
        any.sin_port = htons(port_);
        local = {};
        std::memcpy(local.bytes.data(), &any, sizeof any);
        local.size = sizeof any;
        if (open(local)) return true;
    }
    error_ = "port " + std::to_string(port_) + " cannot be used (" + error_ + ')';
    return false;
}

bool UdpLink::join(const std::string& address) {
    close();
    std::string name;
    port_ = kPort;
    if (!split_address(address, name, port_) || name.empty()) {
        error_ = "\"" + address + "\" is no address";
        return false;
    }
    Address peer;
    if (!find(name, port_, false, peer)) return false;
    for (const std::uint16_t own : {static_cast<std::uint16_t>(port_ + 1U), std::uint16_t{0}}) {
        // A machine that only talks to itself does not open a port to others.
        Address local;
        if (as_sockaddr(peer)->sa_family == AF_INET6) {
            sockaddr_in6 any{}, to{};
            std::memcpy(&to, peer.bytes.data(), sizeof to);
            any.sin6_family = AF_INET6;
            any.sin6_port = htons(own);
            if (IN6_IS_ADDR_LOOPBACK(&to.sin6_addr)) any.sin6_addr = to.sin6_addr;
            std::memcpy(local.bytes.data(), &any, sizeof any);
            local.size = sizeof any;
        } else {
            sockaddr_in any{}, to{};
            std::memcpy(&to, peer.bytes.data(), sizeof to);
            any.sin_family = AF_INET;
            any.sin_port = htons(own);
            if ((ntohl(to.sin_addr.s_addr) >> 24U) == 127U) any.sin_addr = to.sin_addr;
            std::memcpy(local.bytes.data(), &any, sizeof any);
            local.size = sizeof any;
        }
        if (!open(local)) continue;
        peer_ = peer;
        accepted_ = true;
        return true;
    }
    return false;
}

void UdpLink::knock(const std::string& address) {
    if (socket_ == kNone || accepted_) return;
    if (address != knocked_) {      // finding a name can take seconds, in which the game stands still: only once
        knocked_ = address;
        friend_ = {};
        std::string name;
        std::uint16_t port = static_cast<std::uint16_t>(kPort + 1U);
        if (!split_address(address, name, port) || !find(name, port, false, friend_)) friend_ = {};
    }
    if (friend_.size == 0) return;
    auto friend_address = friend_;
    sockaddr_in6 own{};
    Length size = sizeof own;
    if (getsockname(static_cast<Socket>(socket_), reinterpret_cast<sockaddr*>(&own), &size) != 0) return;
    if (own.sin6_family == AF_INET6 && as_sockaddr(friend_address)->sa_family == AF_INET) {
        sockaddr_in plain{};
        std::memcpy(&plain, friend_address.bytes.data(), sizeof plain);
        sockaddr_in6 mapped{};      // ::ffff:a.b.c.d
        mapped.sin6_family = AF_INET6;
        mapped.sin6_port = plain.sin_port;
        auto* const bytes = reinterpret_cast<std::uint8_t*>(&mapped.sin6_addr);
        bytes[10] = bytes[11] = 0xFFU;
        std::memcpy(bytes + 12, &plain.sin_addr, 4U);
        std::memcpy(friend_address.bytes.data(), &mapped, sizeof mapped);
        friend_address.size = sizeof mapped;
    }
    const char nothing = 0;
    (void)::sendto(static_cast<Socket>(socket_), &nothing, 1, 0, as_sockaddr(friend_address), static_cast<Length>(friend_address.size));
}

void UdpLink::send(std::span<const std::uint8_t> packet) {
    if (socket_ == kNone || peer_.size == 0) return;
    (void)::sendto(static_cast<Socket>(socket_), reinterpret_cast<const char*>(packet.data()), static_cast<Length>(packet.size()), 0,
                   as_sockaddr(peer_), static_cast<Length>(peer_.size));
}

std::size_t UdpLink::receive(std::span<std::uint8_t, kLargest> packet) {
    if (socket_ == kNone) return 0U;
    for (int tries = 0; tries < 32; ++tries) {
        Address from;
        Length size = static_cast<Length>(from.bytes.size());
        const auto got = ::recvfrom(static_cast<Socket>(socket_), reinterpret_cast<char*>(packet.data()), static_cast<Length>(packet.size()), 0, as_sockaddr(from), &size);
        if (got < 0) {
            if (nothing_there(last_error())) return 0U;
            continue;       // too long, or an earlier packet did not reach anybody
        }
        from.size = static_cast<int>(size);
        if (accepted_ && !same(from, peer_)) continue;
        if (got == 0) continue;
        if (!accepted_) peer_ = from;
        return static_cast<std::size_t>(got);
    }
    return 0U;
}

bool UdpLink::same(const Address& a, const Address& b) {
    const auto family = as_sockaddr(a)->sa_family;
    if (family != as_sockaddr(b)->sa_family) return false;
    if (family == AF_INET) {
        sockaddr_in x{}, y{};
        std::memcpy(&x, a.bytes.data(), sizeof x);
        std::memcpy(&y, b.bytes.data(), sizeof y);
        return x.sin_port == y.sin_port && std::memcmp(&x.sin_addr, &y.sin_addr, sizeof x.sin_addr) == 0;
    }
    sockaddr_in6 x{}, y{};
    std::memcpy(&x, a.bytes.data(), sizeof x);
    std::memcpy(&y, b.bytes.data(), sizeof y);
    return x.sin6_port == y.sin6_port && std::memcmp(&x.sin6_addr, &y.sin6_addr, sizeof x.sin6_addr) == 0;
}

std::vector<std::string> UdpLink::own_addresses() {
    std::vector<std::string> out;
    const UdpLink started;      // for the library
    if (!started.started_) return out;
    // Which address would be used to reach a machine outside? Connecting a UDP socket sends nothing.
    const auto ask = [&out](int family, const sockaddr* outside, Length size) {
        const auto made = ::socket(family, SOCK_DGRAM, IPPROTO_UDP);
        const auto handle = static_cast<std::uintptr_t>(made);
        if (handle == kNone) return;
        std::array<std::uint8_t, 128> own{};
        Length own_size = static_cast<Length>(own.size());
        std::array<char, 64> text{};
        if (::connect(made, outside, size) == 0 && getsockname(made, reinterpret_cast<sockaddr*>(own.data()), &own_size) == 0 &&
            getnameinfo(reinterpret_cast<const sockaddr*>(own.data()), own_size, text.data(), static_cast<Length>(text.size()), nullptr, 0, NI_NUMERICHOST) == 0)
            out.emplace_back(text.data());
        close_socket(handle);
    };
    sockaddr_in outside{};
    outside.sin_family = AF_INET;
    outside.sin_port = htons(9);
    (void)inet_pton(AF_INET, "192.0.2.1", &outside.sin_addr);       // set aside for documentation, nobody has it
    ask(AF_INET, reinterpret_cast<const sockaddr*>(&outside), sizeof outside);
    sockaddr_in6 outside6{};
    outside6.sin6_family = AF_INET6;
    outside6.sin6_port = htons(9);
    (void)inet_pton(AF_INET6, "2001:db8::1", &outside6.sin6_addr);
    ask(AF_INET6, reinterpret_cast<const sockaddr*>(&outside6), sizeof outside6);
    return out;
}

}  // namespace mslug2::platform
