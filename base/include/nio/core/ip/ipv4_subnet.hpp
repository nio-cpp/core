#pragma once

#include "nio/core/ip/ipv4.hpp"

namespace nio::core
{

namespace details
{
    inline ipv4 subnet_mask(int prefix_len)
    {
        uint32_t res = (prefix_len == 0) ? 0 : ~((1u << (32 - prefix_len)) - 1);
        return ipv4::from_native(res);
    }
}

struct ipv4_subnet
{
    ipv4 ip;
    ipv4 mask;

    static std::optional<ipv4_subnet> parse(std::string_view text) noexcept;

    bool includes(ipv4 ip) const noexcept;

    bool includes(ipv4_subnet another_subnet) const noexcept;

    ipv4 network_address() const noexcept;

    ipv4 broadcast_address() const noexcept;

    std::string to_string() const;

    bool operator==(const ipv4_subnet& rhs) const noexcept = default;
};
}

namespace std
{
template <>
struct formatter<nio::core::ipv4_subnet> : formatter<std::string>
{
    auto format(const nio::core::ipv4_subnet& subnet, auto& ctx) const -> decltype(ctx.out())
    {
        return std::format_to(ctx.out(), "{}", subnet.to_string());
    }
};

}
