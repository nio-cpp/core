#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "nio/core/memory/bytes.hpp"

using namespace nio::core;

TEST(Bytes, ToByteAndBack)
{
    EXPECT_EQ(to_char(to_byte('a')), 'a');
}

TEST(Bytes, ToBytesRoundtripsToStringView)
{
    std::string_view text = "hello";
    std::span<const std::byte> bytes = to_bytes(text);

    ASSERT_EQ(bytes.size(), text.size());
    EXPECT_EQ(to_string_view(bytes), text);
}

TEST(Bytes, ToBytesOfEmptyStringIsEmpty)
{
    EXPECT_TRUE(to_bytes(std::string_view {}).empty());
}

TEST(Bytes, ToStringViewOfEmptySpanIsEmpty)
{
    EXPECT_TRUE(to_string_view(std::span<const std::byte> {}).empty());
}

TEST(Bytes, PipeSyntax)
{
    EXPECT_EQ('a' | to_byte | to_char, 'a');

    std::string_view text = "hello";
    EXPECT_EQ(text | to_bytes | to_string_view, text);
}

namespace
{

template <typename... Ts>
constexpr std::array<std::byte, sizeof...(Ts)> bytes(Ts... values)
{
    return { static_cast<std::byte>(values)... };
}

}

TEST(Bytes, LittleAndBigEndian)
{
    std::array<std::byte, 8> buffer {};

    store_le<uint32_t>(std::span(buffer).first<4>(), 0x11223344);
    EXPECT_EQ(buffer, bytes(0x44, 0x33, 0x22, 0x11, 0, 0, 0, 0));
    EXPECT_EQ(load_le<uint32_t>(std::span(buffer).first<4>()), 0x11223344u);

    store_be<uint64_t>(buffer, 0x0102030405060708);
    EXPECT_EQ(buffer, bytes(0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08));
    EXPECT_EQ(load_be<uint64_t>(buffer), 0x0102030405060708u);
    EXPECT_EQ(load_le<uint64_t>(buffer), 0x0807060504030201u);

    // no alignment needed
    store_le<uint16_t>(std::span(buffer).subspan<1, 2>(), 0xabcd);
    EXPECT_EQ(buffer, bytes(0x01, 0xcd, 0xab, 0x04, 0x05, 0x06, 0x07, 0x08));
    EXPECT_EQ(load_le<uint16_t>(std::span(buffer).subspan<1, 2>()), 0xabcd);
}

namespace
{

struct plain_t
{
    uint32_t a;
    uint16_t b;
    uint16_t c;
};

struct with_pointer_t
{
    int* p;
};

union union_t
{
    uint32_t a;
    float b;
};

static_assert(nio::core::plain_value<plain_t>);
static_assert(nio::core::plain_value<uint64_t>);
static_assert(!nio::core::plain_value<with_pointer_t>);
static_assert(!nio::core::plain_value<int*>);
static_assert(!nio::core::plain_value<union_t>);
static_assert(!nio::core::plain_value<std::string>);

}

TEST(Bytes, LoadAndStoreAPlainValue)
{
    std::array<std::byte, sizeof(plain_t)> buffer {};
    store<plain_t>(buffer, plain_t { .a = 1, .b = 2, .c = 3 });
    const plain_t back = load<plain_t>(buffer);
    EXPECT_EQ(back.a, 1u);
    EXPECT_EQ(back.b, 2u);
    EXPECT_EQ(back.c, 3u);
}

TEST(Bytes, ByteOrderIsConstexpr)
{
    constexpr auto value = [] {
        std::array<std::byte, 4> buffer {};
        store_be<uint32_t>(buffer, 0x01020304);
        return load_le<uint32_t>(buffer);
    }();
    static_assert(value == 0x04030201);
    SUCCEED();
}
