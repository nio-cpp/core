#pragma once

#include <bit>
#include <cassert>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>

#include "nio/core/meta/hash.hpp"

namespace nio::core
{
struct ipv4
{
    static_assert(std::endian::native == std::endian::little || std::endian::native == std::endian::big);

    // big-endian
    using octets_t = std::uint32_t;

    octets_t value;

    constexpr ipv4() noexcept
        : value(0)
    {
    }

    static ipv4 from_native(std::uint32_t ip = 0) noexcept;
    static ipv4 from_big_endian(std::uint32_t ip = 0) noexcept;

    // core::error if `text` is not an address
    explicit ipv4(std::string_view text);

    static std::optional<ipv4> parse(std::string_view text) noexcept;

    ipv4(std::uint8_t o1, std::uint8_t o2, std::uint8_t o3, std::uint8_t o4) noexcept;

    bool bit_from_msb(std::uint8_t idx) const noexcept;

    std::strong_ordering operator<=>(const ipv4& rhs) const noexcept = default;

    std::uint32_t as_native() const noexcept;

    std::uint32_t as_big_endian() const noexcept;

    std::int8_t popcount() const noexcept;

    std::string to_string() const;

    // "11000000.10101000.00000000.00000001"
    std::string to_bit_string() const;

private:
    static constexpr bool is_le = std::endian::native == std::endian::little;
};

}

namespace std
{
template <>
struct formatter<nio::core::ipv4> : formatter<std::string>
{
    auto format(const nio::core::ipv4& ip, auto& ctx) const -> decltype(ctx.out())
    {
        return std::format_to(ctx.out(), "{}", ip.to_string());
    }
};

template <>
struct hash<nio::core::ipv4> : hash<std::size_t>
{

    std::size_t operator()(const nio::core::ipv4& i) const noexcept
    {
        return nio::hash_value(i.as_big_endian());
    }
};

}
