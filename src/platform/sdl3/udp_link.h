#pragma once

// hal::Datagrams over UDP, for Windows and for everything with BSD sockets. IPv4 and IPv6.

#include "mslug2/hal/network.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mslug2::platform {

class UdpLink final : public hal::Datagrams {
public:
    static constexpr std::uint16_t kPort = 7845;

    UdpLink();
    ~UdpLink() override;
    UdpLink(const UdpLink&) = delete;
    UdpLink& operator=(const UdpLink&) = delete;

    // Waits for anybody at a port: "", "7845" or "127.0.0.1:7845", which only this machine can reach.
    bool host(const std::string& where);
    // Talks to one machine: "192.168.1.20", "name:7845", "[2001:db8::1]:7845". Uses the port after the host's on this side if
    // it is free.
    bool join(const std::string& address);
    // The host's side of a connection through two routers that nobody has set up: sends something to the friend's machine, so
    // that the own router lets its packets in.
    void knock(const std::string& address);
    [[nodiscard]] const std::string& error() const { return error_; }
    [[nodiscard]] std::uint16_t port() const { return port_; }

    void send(std::span<const std::uint8_t> packet) override;
    std::size_t receive(std::span<std::uint8_t, kLargest> packet) override;
    void accept() override { accepted_ = true; }

    // Where other machines in the same network reach this one.
    static std::vector<std::string> own_addresses();

private:
    struct Address {
        alignas(8) std::array<std::uint8_t, 128> bytes{};
        int size = 0;
    };
    bool open(const Address& local);
    bool find(const std::string& name, std::uint16_t port, bool own, Address& out);
    void close();
    static bool same(const Address& a, const Address& b);

    std::uintptr_t socket_;
    Address peer_{}, friend_{};
    std::string knocked_{};         // whose address `friend_` is
    bool accepted_ = false, started_ = false;
    std::uint16_t port_ = 0U;
    std::string error_{};
};

// "name:port" taken apart; an address without a port gets `port`. False if the port is none.
bool split_address(const std::string& text, std::string& name, std::uint16_t& port);

}  // namespace mslug2::platform
