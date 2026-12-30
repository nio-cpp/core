#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "nio/core/ip/host.hpp"

using namespace nio::core;

static_assert(host_without_port("example.com:443") == "example.com");
static_assert(host_without_port("[2001:db8::1]:443") == "2001:db8::1");
static_assert(host_without_port("2001:db8::80") == "2001:db8::80");
static_assert(noexcept(host_without_port(std::declval<std::string_view>())));

TEST(HostWithoutPort, HostForms)
{
    constexpr std::pair<std::string_view, std::string_view> cases[] {
        { "", "" },
        { "example.com", "example.com" },
        { "EXAMPLE.COM.:443", "EXAMPLE.COM." },
        { "192.0.2.1:8080", "192.0.2.1" },
        { "[2001:db8::1]:443", "2001:db8::1" },
        { "[2001:db8::1]", "2001:db8::1" },
        { "2001:db8::80", "2001:db8::80" },
        { "::ffff:192.0.2.1", "::ffff:192.0.2.1" },
        { "[::ffff:192.0.2.1]:443", "::ffff:192.0.2.1" },
    };
    for (const auto& [input, expected] : cases) {
        SCOPED_TRACE(input);
        EXPECT_EQ(host_without_port(input), expected);
    }
}

TEST(HostWithoutPort, UnrecognizedSuffixesArePreserved)
{
    constexpr std::string_view cases[] {
        "example.com:",
        "example.com:service",
        "example.com:+443",
        "example.com:-443",
        "example.com:443extra",
        "example.com:443 ",
        "[2001:db8::1",
        "[2001:db8::1]:",
        "[2001:db8::1]:service",
        "[2001:db8::1]:443extra",
        "[2001:db8::1]]:443",
        "https://example.com:443",
    };
    for (const auto input : cases) {
        SCOPED_TRACE(input);
        EXPECT_EQ(host_without_port(input), input);
    }
}

TEST(HostWithoutPort, HostAndPortAreNotValidated)
{
    constexpr std::pair<std::string_view, std::string_view> cases[] {
        { "example.com:0", "example.com" },
        { "example.com:000443", "example.com" },
        { "example.com:65536", "example.com" },
        { "[not-an-ip]:443", "not-an-ip" },
        { ":443", "" },
        { "[]:443", "" },
    };
    for (const auto& [input, expected] : cases) {
        SCOPED_TRACE(input);
        EXPECT_EQ(host_without_port(input), expected);
    }
}

TEST(HostWithoutPort, ResultBorrowsInputStorage)
{
    const std::string domain = "example.com:443";
    const auto domain_host = host_without_port(domain);
    EXPECT_EQ(domain_host.data(), domain.data());
    EXPECT_EQ(domain_host, "example.com");

    const std::string ipv6_host = "[2001:db8::1]:443";
    const auto address = host_without_port(ipv6_host);
    EXPECT_EQ(address.data(), ipv6_host.data() + 1);
    EXPECT_EQ(address, "2001:db8::1");

    const std::string invalid = "example.com:service";
    const auto unchanged = host_without_port(invalid);
    EXPECT_EQ(unchanged.data(), invalid.data());
    EXPECT_EQ(unchanged.size(), invalid.size());

    const std::string_view empty;
    EXPECT_EQ(host_without_port(empty).data(), empty.data());
}

TEST(IsIp, AcceptsAddressLiterals)
{
    constexpr std::string_view literals[] {
        "0.0.0.0",
        "192.0.2.1",
        "255.255.255.255",
        "::",
        "::1",
        "2001:db8::1",
        "::ffff:192.0.2.128",
    };
    for (const auto literal : literals) {
        SCOPED_TRACE(literal);
        EXPECT_TRUE(is_ip(literal));
    }
}

TEST(IsIp, RejectsOtherText)
{
    constexpr std::string_view inputs[] {
        "",
        "example.com",
        "256.0.0.1",
        "192.0.2",
        "1::2::3",
        "1:2:3:4:5:6:7:8:9",
        "192.0.2.1:443",
        "[2001:db8::1]",
        "[2001:db8::1]:443",
        "fe80::1%eth0",
        " 192.0.2.1",
        "192.0.2.1 ",
        " 2001:db8::1",
        "2001:db8::1\n",
    };
    for (const auto input : inputs) {
        SCOPED_TRACE(input);
        EXPECT_FALSE(is_ip(input));
    }
    EXPECT_FALSE(is_ip(std::string_view {}));
}

TEST(IsIp, AcceptsBoundedViews)
{
    constexpr std::string_view ipv4_text = "192.0.2.1:443";
    constexpr std::string_view ipv6_text = "::ffff:192.0.2.128:443";

    EXPECT_TRUE(is_ip(ipv4_text.substr(0, ipv4_text.find(':'))));
    EXPECT_TRUE(is_ip(ipv6_text.substr(0, ipv6_text.rfind(':'))));
}

TEST(IsIp, ChecksTheEntireView)
{
    const char ipv4_text[] = "192.0.2.1\0suffix";
    EXPECT_FALSE(is_ip(std::string_view(ipv4_text, sizeof(ipv4_text) - 1)));

    const char ipv6_text[] = "2001:db8::1\0suffix";
    EXPECT_FALSE(is_ip(std::string_view(ipv6_text, sizeof(ipv6_text) - 1)));
}
