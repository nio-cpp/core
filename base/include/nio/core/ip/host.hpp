#pragma once

#include <algorithm>
#include <string_view>

#include "nio/core/ip/ipv4.hpp"
#include "nio/core/ip/ipv6.hpp"

namespace nio::core
{

/*
Only a decimal port goes, with the brackets of IPv6; the host and the port range are not checked

    "example.com:443"     -> "example.com"
    "[2001:db8::1]:443"   -> "2001:db8::1"
    "2001:db8::80"        -> "2001:db8::80"
    "example.com:service" -> "example.com:service"
*/
[[nodiscard]] inline constexpr std::string_view host_without_port(std::string_view host) noexcept
{
    const auto is_digits = [](std::string_view text) {
        return !text.empty() && std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; });
    };
    if (host.starts_with('[')) {
        const auto closing = host.find(']');
        if (closing != std::string_view::npos) {
            const auto suffix = host.substr(closing + 1);
            if (suffix.empty() || (suffix.starts_with(':') && is_digits(suffix.substr(1)))) {
                return host.substr(1, closing - 1);
            }
        }
        return host;
    }
    const auto colon = host.find(':');
    if (colon != std::string_view::npos && is_digits(host.substr(colon + 1))) {
        return host.substr(0, colon);
    }
    return host;
}

// false with a port, brackets or spaces around the address
[[nodiscard]] inline constexpr bool is_ip(std::string_view text)
{
    return ipv4::parse(text).has_value() || ipv6::parse(text).has_value();
}

}
