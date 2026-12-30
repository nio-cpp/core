#pragma once

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>

#include "nio/core/meta/hash.hpp"

namespace nio::core
{

struct ipv6
{
    // the layout of sockaddr_in6::sin6_addr
    using octets_t = std::array<std::uint8_t, 16>;

    octets_t octets {};

    constexpr ipv6() noexcept = default;

    static constexpr ipv6 from_bytes(const octets_t& bytes) noexcept
    {
        ipv6 out;
        out.octets = bytes;
        return out;
    }

    // core::error if `text` is not an address
    explicit ipv6(std::string_view text);

    static std::optional<ipv6> parse(std::string_view text) noexcept;

    std::strong_ordering operator<=>(const ipv6&) const noexcept = default;

    const octets_t& bytes() const noexcept
    {
        return octets;
    }

    std::string to_string() const;
};

}

namespace std
{
template <>
struct formatter<nio::core::ipv6> : formatter<std::string>
{
    auto format(const nio::core::ipv6& ip, auto& ctx) const -> decltype(ctx.out())
    {
        return std::format_to(ctx.out(), "{}", ip.to_string());
    }
};

template <>
struct hash<nio::core::ipv6> : hash<std::size_t>
{
    std::size_t operator()(const nio::core::ipv6& ip) const noexcept
    {
        std::size_t seed = 0;
        for (std::uint8_t byte : ip.bytes()) {
            nio::hash_combine(seed, byte);
        }
        return seed;
    }
};

}
