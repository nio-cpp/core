#include <gtest/gtest.h>

#include "nio/core/meta/constexpr_string.hpp"

using namespace nio::core;

TEST(ce_string, holds_the_value_it_was_constructed_from)
{
    ce_string s = "hello";
    EXPECT_EQ(s, "hello");
    EXPECT_EQ(s.size(), 5u);
    EXPECT_FALSE(s.empty());
}

TEST(ce_string, default_constructed_is_empty)
{
    ce_string s;
    EXPECT_TRUE(s.empty());
    EXPECT_EQ(s.size(), 0u);
}

TEST(ce_string, different_values_compare_unequal)
{
    ce_string a = "foo";
    ce_string b = "bar";
    EXPECT_FALSE(a == "bar");
    EXPECT_TRUE(a == "foo");
    (void) b;
}

TEST(ce_string, takes_a_string_view_and_a_pointer_of_its_length)
{
    constexpr std::string_view view = "hello";
    static_assert(ce_string<view.size()> { view } == "hello");

    const char* pointer = "hello";
    EXPECT_EQ(ce_string<5> { pointer }, "hello");
    EXPECT_THROW(ce_string<4> { pointer }, std::runtime_error);
    EXPECT_THROW(ce_string<6> { view }, std::runtime_error);
}

TEST(ce_string, length_is_not_limited)
{
    constexpr ce_string s = "a string that is longer than sixty four characters, the former capacity of ce_string";
    static_assert(s.size() > 64);
    EXPECT_EQ(std::string_view { s.data() }, s.as_string_view());
}

TEST(ce_string, concatenates_at_compile_time)
{
    static_assert(ce_string { "Array(" } + ce_string { "String" } + ce_string { ")" } == "Array(String)");
}
