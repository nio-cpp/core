#include "nio/core/ip/ipv4.hpp"

#include <array>
#include <charconv>
#include <string_view>

#include "nio/core/error.hpp"
#include "nio/core/unreachable.hpp"

namespace nio::core
{

namespace
{
    constexpr std::uint32_t byteswap(std::uint32_t value) noexcept
    {
        return ((value & 0x000000ffU) << 24) | ((value & 0x0000ff00U) << 8) | ((value & 0x00ff0000U) >> 8)
            | ((value & 0xff000000U) >> 24);
    }

    std::string to_string_tochars(std::array<std::uint8_t, 4> bytes)
    {
        char buf[16];
        char* end = buf + 16;
        std::to_chars_result res;
        res.ptr = buf;
        res = std::to_chars(res.ptr, end, bytes[0]);
        if (res.ec != std::errc {}) {
            nio::core::unreachable();
        }
        *res.ptr = '.';
        res = std::to_chars(res.ptr + 1, end, bytes[1]);
        if (res.ec != std::errc {}) {
            nio::core::unreachable();
        }
        *res.ptr = '.';
        res = std::to_chars(res.ptr + 1, end, bytes[2]);
        if (res.ec != std::errc {}) {
            nio::core::unreachable();
        }
        *res.ptr = '.';
        res = std::to_chars(res.ptr + 1, end, bytes[3]);
        return std::string(buf, res.ptr);
    }

    std::optional<std::uint8_t> parse_octet(std::string_view text) noexcept
    {
        if (text.empty()) {
            return std::nullopt;
        }
        if (text.size() > 1 && text.front() == '0') {
            return std::nullopt;
        }

        unsigned int octet {};
        const auto* begin = text.data();
        const auto* end = text.data() + text.size();
        const auto [ptr, ec] = std::from_chars(begin, end, octet);
        if (ec != std::errc {} || ptr != end || octet > 255) {
            return std::nullopt;
        }
        return static_cast<std::uint8_t>(octet);
    }
}

ipv4 ipv4::from_native(std::uint32_t ip) noexcept
{
    ipv4 out;
    if constexpr (is_le) {
        ip = byteswap(ip);
    }
    out.value = ip;
    return out;
}

ipv4 ipv4::from_big_endian(std::uint32_t ip) noexcept
{
    ipv4 out;

    out.value = ip;

    return out;
}

ipv4::ipv4(std::string_view text)
{
    std::optional<ipv4> parsed = parse(text);
    if (parsed) {
        *this = parsed.value();
    } else {
        throw core::error("Can't parse `{}` to ipv4", text);
    }
}

std::optional<ipv4> ipv4::parse(std::string_view text) noexcept
{
    std::array<std::uint8_t, 4> octets {};
    std::string_view rest = text;

    for (std::size_t i = 0; i < octets.size(); ++i) {
        const auto dot = rest.find('.');
        if (i + 1 == octets.size()) {
            if (dot != std::string_view::npos) {
                return std::nullopt;
            }
        } else if (dot == std::string_view::npos) {
            return std::nullopt;
        }

        const auto octet = parse_octet(rest.substr(0, dot));
        if (!octet) {
            return std::nullopt;
        }
        octets[i] = *octet;

        if (dot != std::string_view::npos) {
            rest.remove_prefix(dot + 1);
        } else {
            rest = {};
        }
    }

    if (!rest.empty()) {
        return std::nullopt;
    }

    return ipv4(octets[0], octets[1], octets[2], octets[3]);
}

ipv4::ipv4(std::uint8_t o1, std::uint8_t o2, std::uint8_t o3, std::uint8_t o4) noexcept
{
    // clang-format off
    if constexpr (is_le) {
        value = 
            std::uint32_t(o4) << 24 |
            std::uint32_t(o3) << 16 | 
            std::uint32_t(o2) << 8 | 
            std::uint32_t(o1) << 0;
    }
    else {
        value = 
            std::uint32_t(o1) << 24 |
            std::uint32_t(o2) << 16 | 
            std::uint32_t(o3) << 8 | 
            std::uint32_t(o4) << 0;
    }
    // clang-format on
}

std::uint32_t ipv4::as_native() const noexcept
{
    if constexpr (is_le) {
        return byteswap(value);
    } else {
        return value;
    }
}

std::uint32_t ipv4::as_big_endian() const noexcept
{
    return value;
}

std::int8_t ipv4::popcount() const noexcept
{
    return std::popcount(value);
}

std::string ipv4::to_string() const
{
    auto octets = std::bit_cast<std::array<uint8_t, 4>>(value);
    return to_string_tochars(octets);
}

bool ipv4::bit_from_msb(std::uint8_t idx) const noexcept
{
    return (as_native() >> (31 - idx)) & 1U;
}

std::string ipv4::to_bit_string() const
{
    std::string out;
    out.resize(35, '.');
    std::size_t cur = 0;
    for (std::size_t i = 0; i < 4; i++) {
        for (std::size_t j = 0; j < 8; j++) {
            out[cur++] = '0' + bit_from_msb(8 * i + j);
        }
        cur++;
    }
    return out;
}

}
