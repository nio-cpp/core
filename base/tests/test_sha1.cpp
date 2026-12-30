#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "gtest_formatter.hpp"
#include "nio/core/encoding/sha1.hpp"

namespace
{

constexpr std::string_view hex_chars = "0123456789abcdef";

inline std::vector<std::byte> to_bytes(const std::string& str)
{
    return std::vector<std::byte>(reinterpret_cast<const std::byte*>(str.data()), reinterpret_cast<const std::byte*>(str.data() + str.size()));
}

inline std::string digest_to_hex(const std::span<std::byte, 20> digest)
{
    std::string hex;
    hex.reserve(40);
    for (auto b : digest) {
        hex.push_back(hex_chars[uint8_t(b) >> 4]);
        hex.push_back(hex_chars[uint8_t(b) & 0xF]);
    }
    return hex;
}

}

TEST(Sha1EncodeTest, EmptyString)
{
    std::vector<std::byte> input = to_bytes("");
    std::array<std::byte, 20> out {};
    nio::core::sha1_encode(input, out);
    EXPECT_EQ(digest_to_hex(out), "da39a3ee5e6b4b0d3255bfef95601890afd80709");
}

TEST(Sha1EncodeTest, HelloWorld)
{
    std::vector<std::byte> input = to_bytes("Hello, World!");
    std::array<std::byte, 20> out {};
    nio::core::sha1_encode(input, out);
    EXPECT_EQ(digest_to_hex(out), "0a0a9f2a6772942557ab5355d76af442f8f65e01");
}

TEST(Sha1EncodeTest, LongString)
{
    std::string input("aaaaaaaaaaaaaaaaaaaaaaaa");
    std::vector<std::byte> bytes = to_bytes(input);
    std::array<std::byte, 20> out {};
    nio::core::sha1_encode(bytes, out);
    EXPECT_EQ(digest_to_hex(out), "b1c76aec7674865d5346b3b0d1cb2c223c53e73e");
}

TEST(Sha1EncodeTest, OneBlockMinusOne)
{
    std::string input("xxxxxxxxxxxxxxxxxxxxxxxxxxx");
    std::vector<std::byte> bytes = to_bytes(input);
    std::array<std::byte, 20> out {};
    nio::core::sha1_encode(bytes, out);
    EXPECT_EQ(digest_to_hex(out), "6fc065b11399e0d9523527aa593107f9301ec1f5");
}

TEST(Sha1EncodeTest, ExactlyOneBlock)
{
    std::string input("yyy");
    std::vector<std::byte> bytes = to_bytes(input);
    std::array<std::byte, 20> out {};
    nio::core::sha1_encode(bytes, out);
    EXPECT_EQ(digest_to_hex(out), "186154712b2d5f6791d85b9a0987b98fa231779c");
}
