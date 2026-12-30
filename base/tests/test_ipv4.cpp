

#include <gtest/gtest.h>
#include <gtest_formatter.hpp>

#include "nio/core/ip/ipv4.hpp"
#include "nio/core/ip/ipv4_subnet.hpp"

using namespace nio::core;

TEST(IpTestBasics, ToString)
{
    ipv4 ip { 192, 168, 1, 100 };
    ASSERT_EQ(std::format("{}", ip), "192.168.1.100");
}

TEST(IpTestBasics, Parse)
{
    ipv4 ip("192.168.1.100");
    ipv4 expected(192, 168, 1, 100);
    ASSERT_EQ(ip, expected);
}

TEST(IpTestBasics, ToBitString)
{
    ipv4 ip("192.168.1.200");
    std::string expected = "11000000.10101000.00000001.11001000";
    std::string got = ip.to_bit_string();
    ASSERT_EQ(expected, got);
}

TEST(IpTestBasics, Subnet1)
{
    ipv4_subnet subnet {
        .ip = { ipv4("192.168.0.0") },
        .mask = { ipv4("255.255.255.0") }
    };
    EXPECT_EQ("192.168.0.0/24", subnet.to_string());
    EXPECT_TRUE(subnet.includes(ipv4("192.168.0.100")));
    EXPECT_FALSE(subnet.includes(ipv4("192.168.1.100")));
}

TEST(IpTestBasics, Subnet2)
{
    ipv4_subnet subnet {
        .ip = { ipv4("10.0.0.0") },
        .mask = { ipv4("255.255.0.0") }
    };
    EXPECT_EQ("10.0.0.0/16", subnet.to_string());
    EXPECT_TRUE(subnet.includes(ipv4("10.0.255.255")));
    EXPECT_FALSE(subnet.includes(ipv4("10.1.0.1")));
}

TEST(IpTestBasics, Subnet3)
{
    ipv4_subnet subnet {
        .ip = { ipv4("172.16.0.0") },
        .mask = { ipv4("255.255.240.0") }
    };
    EXPECT_EQ("172.16.0.0/20", subnet.to_string());
    EXPECT_TRUE(subnet.includes(ipv4("172.16.15.254")));
    EXPECT_FALSE(subnet.includes(ipv4("172.16.16.1")));
}

TEST(IpTestBasics, Subnet4)
{
    ipv4_subnet subnet {
        .ip = { ipv4("192.168.100.0") },
        .mask = { ipv4("255.255.255.192") }
    };
    EXPECT_EQ("192.168.100.0/26", subnet.to_string());
    EXPECT_TRUE(subnet.includes(ipv4("192.168.100.63")));
    EXPECT_FALSE(subnet.includes(ipv4("192.168.100.64")));
}

TEST(IpTestBasics, Subnet5)
{
    ipv4_subnet subnet {
        .ip = { ipv4("172.20.128.0") },
        .mask = { ipv4("255.255.252.0") }
    };
    EXPECT_EQ("172.20.128.0/22", subnet.to_string());
    EXPECT_TRUE(subnet.includes(ipv4("172.20.131.255")));
    EXPECT_FALSE(subnet.includes(ipv4("172.20.132.0")));
}

TEST(IpTestBasics, SubnetParse)
{
    ipv4_subnet got = ipv4_subnet::parse("172.20.128.0/22").value();
    ipv4_subnet expected {
        .ip = { ipv4("172.20.128.0") },
        .mask = { ipv4("255.255.252.0") }
    };
    EXPECT_EQ(got, expected);
}

TEST(IpTestBasics, SubnetParseMinimalPrefix)
{
    ipv4_subnet got = ipv4_subnet::parse("10.0.0.0/0").value();
    ipv4_subnet expected {
        .ip = { ipv4("10.0.0.0") },
        .mask = { ipv4("0.0.0.0") }
    };
    EXPECT_EQ(got, expected);
}

TEST(IpTestBasics, SubnetParseMaximalPrefix)
{
    ipv4_subnet got = ipv4_subnet::parse("192.168.1.1/32").value();
    ipv4_subnet expected {
        .ip = { ipv4("192.168.1.1") },
        .mask = { ipv4("255.255.255.255") }
    };
    EXPECT_EQ(got, expected);
}

TEST(IpTestBasics, SubnetParseTypicalPrefixes)
{
    auto subnet8 = ipv4_subnet::parse("10.0.0.0/8").value();
    EXPECT_EQ(subnet8.mask, ipv4("255.0.0.0"));

    auto subnet16 = ipv4_subnet::parse("172.16.0.0/16").value();
    EXPECT_EQ(subnet16.mask, ipv4("255.255.0.0"));

    auto subnet24 = ipv4_subnet::parse("192.168.1.0/24").value();
    EXPECT_EQ(subnet24.mask, ipv4("255.255.255.0"));

    auto subnet30 = ipv4_subnet::parse("10.0.0.0/30").value();
    EXPECT_EQ(subnet30.mask, ipv4("255.255.255.252"));
}

TEST(IpTestBasics, SubnetParseEdgeCases)
{
    // RFC 3021
    auto subnet31 = ipv4_subnet::parse("192.168.1.0/31").value();
    EXPECT_EQ(subnet31.mask, ipv4("255.255.255.254"));

    auto subnet13 = ipv4_subnet::parse("10.0.0.0/13").value();
    EXPECT_EQ(subnet13.mask, ipv4("255.248.0.0"));

    auto subnet19 = ipv4_subnet::parse("192.168.0.0/19").value();
    EXPECT_EQ(subnet19.mask, ipv4("255.255.224.0"));
}

TEST(IpTestBasics, SubnetParseInvalidFormat)
{
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0/").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("/24").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0/22/extra").has_value());
}

TEST(IpTestBasics, SubnetParseInvalidPrefix)
{
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0/33").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0/-1").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0/abc").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0/1.5").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0/ 24").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0/99999").has_value());
}

TEST(IpTestBasics, SubnetParseInvalidIP)
{
    EXPECT_FALSE(ipv4_subnet::parse("256.1.1.1/24").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.300.0/22").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20/22").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128/22").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("abc.def.ghi.jkl/24").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0.1/24").has_value());
}

TEST(IpTestBasics, SubnetParseWhitespace)
{
    EXPECT_FALSE(ipv4_subnet::parse(" 172.20.128.0/22").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0/22 ").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172.20.128.0 /22").has_value());
    EXPECT_FALSE(ipv4_subnet::parse("172. 20.128.0/22").has_value());
}

TEST(IpTestBasics, SubnetParseSpecialAddresses)
{
    auto loopback = ipv4_subnet::parse("127.0.0.1/8").value();
    EXPECT_EQ(loopback.ip, ipv4("127.0.0.1"));
    EXPECT_EQ(loopback.mask, ipv4("255.0.0.0"));

    auto broadcast = ipv4_subnet::parse("255.255.255.255/32").value();
    EXPECT_EQ(broadcast.ip, ipv4("255.255.255.255"));

    auto zero = ipv4_subnet::parse("0.0.0.0/0").value();
    EXPECT_EQ(zero.ip, ipv4("0.0.0.0"));
}
