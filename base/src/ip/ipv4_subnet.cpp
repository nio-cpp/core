#include "nio/core/ip/ipv4_subnet.hpp"

#include <charconv>

#include "nio/core/error.hpp"

namespace nio::core
{

std::optional<ipv4_subnet> ipv4_subnet::parse(std::string_view str) noexcept
{
    auto slash = str.find('/');
    if (slash == str.npos) {
        return std::nullopt;
    }

    ipv4_subnet res;
    if (std::optional<ipv4> ip = ipv4::parse(str.substr(0, slash)); ip) {
        res.ip = ip.value();
    } else {
        return std::nullopt;
    }

    auto text = str.substr(slash + 1);
    std::uint8_t bits {};
    auto [p, err] = std::from_chars(text.data(), text.data() + text.size(), bits);
    if (err != std::errc {} || p != text.data() + text.size()) {
        return std::nullopt;
    }
    if (bits > 32) {
        return std::nullopt;
    }
    res.mask = ipv4(details::subnet_mask(bits));
    return res;
}

bool ipv4_subnet::includes(ipv4 ip_) const noexcept
{
    return ipv4::from_big_endian(ip_.as_big_endian() & mask.as_big_endian()) == network_address();
}

ipv4 ipv4_subnet::network_address() const noexcept
{
    return ipv4::from_big_endian(ip.as_big_endian() & mask.as_big_endian());
}

ipv4 ipv4_subnet::broadcast_address() const noexcept
{
    return ipv4::from_big_endian(ip.as_big_endian() | ~mask.as_big_endian());
}

std::string ipv4_subnet::to_string() const
{
    return std::format("{}/{}", ip, mask.popcount());
}

bool ipv4_subnet::includes(ipv4_subnet another_subnet) const noexcept
{
    uint32_t this_network = ip.as_big_endian() & mask.as_big_endian();
    uint32_t this_mask = mask.as_big_endian();

    uint32_t other_network = another_subnet.ip.as_big_endian() & another_subnet.mask.as_big_endian();
    uint32_t other_mask = another_subnet.mask.as_big_endian();

    return (this_network == (other_network & this_mask)) && (this_mask <= other_mask);
}
}
