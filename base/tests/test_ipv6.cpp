#include <gtest/gtest.h>
#include <gtest_formatter.hpp>

#include "nio/core/error.hpp"
#include "nio/core/ip/ipv6.hpp"

using namespace nio::core;

TEST(Ipv6, ToString)
{
    EXPECT_EQ(std::format("{}", ipv6("fc00:1de:c001::1")), "fc00:1de:c001::1");
}

TEST(Ipv6, RoundtripAllZero)
{
    EXPECT_EQ(ipv6("::").to_string(), "::");
}

TEST(Ipv6, RoundtripLeadingCompression)
{
    EXPECT_EQ(ipv6("::1").to_string(), "::1");
}

TEST(Ipv6, RoundtripTrailingCompression)
{
    EXPECT_EQ(ipv6("1::").to_string(), "1::");
}

TEST(Ipv6, DropsLeadingZerosInGroups)
{
    EXPECT_EQ(ipv6("2001:0db8:0000:0000:0000:ff00:0042:8329").to_string(), "2001:db8::ff00:42:8329");
}

TEST(Ipv6, CompressesLongestZeroRun)
{
    EXPECT_EQ(ipv6("a:0:0:b:0:0:0:c").to_string(), "a:0:0:b::c");
}

TEST(Ipv6, ParsesUppercase)
{
    EXPECT_EQ(ipv6("FC00:1DE:C001::1").to_string(), "fc00:1de:c001::1");
}

TEST(Ipv6, EmbeddedIpv4Roundtrip)
{
    EXPECT_EQ(ipv6("::ffff:192.0.2.128").to_string(), "::ffff:192.0.2.128");
}

TEST(Ipv6, EmbeddedIpv4WithoutCompression)
{
    EXPECT_EQ(ipv6("0:0:0:0:0:ffff:192.0.2.128").to_string(), "::ffff:192.0.2.128");
}

TEST(Ipv6, FullAddressNoCompression)
{
    EXPECT_EQ(ipv6("1:2:3:4:5:6:7:8").to_string(), "1:2:3:4:5:6:7:8");
}

TEST(Ipv6, Equality)
{
    EXPECT_EQ(ipv6("::1"), ipv6("0:0:0:0:0:0:0:1"));
}

TEST(Ipv6, ParseRejectsEmpty)
{
    EXPECT_FALSE(ipv6::parse(""));
}

TEST(Ipv6, ParseRejectsGarbage)
{
    EXPECT_FALSE(ipv6::parse("not-an-ip"));
}

TEST(Ipv6, ParseRejectsTooManyGroups)
{
    EXPECT_FALSE(ipv6::parse("1:2:3:4:5:6:7:8:9"));
}

TEST(Ipv6, ParseRejectsDoubleColonWithFullGroups)
{
    EXPECT_FALSE(ipv6::parse("1:2:3::4:5:6:7:8"));
}

TEST(Ipv6, ParseRejectsMultipleDoubleColons)
{
    EXPECT_FALSE(ipv6::parse("1::2::3"));
}

TEST(Ipv6, ParseRejectsOverlongGroup)
{
    EXPECT_FALSE(ipv6::parse("12345::1"));
}

TEST(Ipv6, ParseRejectsInvalidHex)
{
    EXPECT_FALSE(ipv6::parse("gggg::1"));
}

TEST(Ipv6, ConstructorThrowsOnInvalid)
{
    EXPECT_THROW(ipv6("not-an-ip"), error);
}
