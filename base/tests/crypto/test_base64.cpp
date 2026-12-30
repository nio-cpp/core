#include <array>
#include <cstddef>
#include <format>
#include <span>
#include <string>

#include <gtest/gtest.h>

#include "nio/core/encoding/base64.hpp"

using namespace nio;

namespace
{

// Test cases from: https://www.rfc-editor.org/info/rfc4648/#section-10
static_assert([] {
    std::array bytes { std::byte { 'f' }, std::byte { 'o' }, std::byte { 'o' }, std::byte { 'b' }, std::byte { 'a' }, std::byte { 'r' } };
    const auto input = std::span(bytes);
    return core::to_base64(input.first(0)) == ""
        && core::to_base64(input.first(1)) == "Zg=="
        && core::to_base64(input.first(2)) == "Zm8="
        && core::to_base64(input.first(3)) == "Zm9v"
        && core::to_base64(input.first(4)) == "Zm9vYg=="
        && core::to_base64(input.first(5)) == "Zm9vYmE="
        && core::to_base64(input) == "Zm9vYmFy";
}());

static_assert(core::from_base64("") == "");
static_assert(core::from_base64("Zg==") == "f");
static_assert(core::from_base64("Zm8=") == "fo");
static_assert(core::from_base64("Zm9v") == "foo");
static_assert(core::from_base64("Zm9vYg==") == "foob");
static_assert(core::from_base64("Zm9vYmE=") == "fooba");
static_assert(core::from_base64("Zm9vYmFy") == "foobar");

static_assert([] {
    std::array bytes { std::byte { 0xFB }, std::byte { 0xFF }, std::byte { 0x00 } };
    return core::to_base64(bytes) == "+/8A";
}());

static_assert(core::from_base64("SGVsbG8sIFdvcmxkIQ").error() == core::base64_errc::invalid_length);
static_assert(core::from_base64("Zg=").error() == core::base64_errc::invalid_length);
static_assert(core::from_base64("Z").error() == core::base64_errc::invalid_length);

static_assert(core::from_base64("SGVsbG8s#V3cmxkIQ==").error() == core::base64_errc::invalid_character);
static_assert(core::from_base64("Zm9v-_==").error() == core::base64_errc::invalid_character);

static_assert(core::from_base64("AB=CDEFG").error() == core::base64_errc::invalid_padding);
static_assert(core::from_base64("Z===").error() == core::base64_errc::invalid_padding);
static_assert(core::from_base64("====").error() == core::base64_errc::invalid_padding);
static_assert(core::from_base64("Zg==Zg==").error() == core::base64_errc::invalid_padding);

// every byte value and every length of the last group; clang stops a constant evaluation after 2^20 steps
// (https://clang.llvm.org/docs/UsersManual.html#cmdoption-fconstexpr-steps), so no longer inputs here
constexpr bool round_trips()
{
    std::array<std::byte, 256> data {};
    std::string all;
    for (std::size_t i = 0; i < data.size(); ++i) {
        data[i] = static_cast<std::byte>(i);
        all += static_cast<char>(i);
    }
    for (std::size_t size : { 0, 1, 2, 3, 4, 5, 256 }) {
        const std::string bytes = all.substr(all.size() - size);
        if (core::from_base64(core::to_base64(std::span(data).last(size))) != bytes)
            return false;
    }
    return true;
}
static_assert(round_trips());

}

TEST(Base64, RoundTripsLargeInputAtRuntime)
{
    std::string input(1000000, 'A');
    EXPECT_EQ(core::from_base64(core::to_base64(std::as_writable_bytes(std::span(input)))), input);
}

TEST(Base64, FormatsError)
{
    EXPECT_EQ(std::format("{}", core::base64_errc::invalid_padding), "invalid_padding");
}
