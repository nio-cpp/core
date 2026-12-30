#include <format>
#include <functional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>

#include <gtest/gtest.h>

#include "nio/core/string/zstring_view.hpp"

using namespace nio::core;

static_assert(!std::is_constructible_v<zstring_view, std::nullptr_t>);
static_assert(std::is_convertible_v<zstring_view, std::string_view>);

TEST(ZstringView, DefaultConstructsToEmptyCString)
{
    zstring_view view;

    EXPECT_TRUE(view.empty());
    EXPECT_EQ(view.size(), 0);
    ASSERT_NE(view.c_str(), nullptr);
    EXPECT_STREQ(view.c_str(), "");
}

TEST(ZstringView, ConstructFromLiteral)
{
    zstring_view view = "hello";

    EXPECT_EQ(view.size(), 5);
    EXPECT_EQ(std::string_view(view), "hello");
    EXPECT_STREQ(view.c_str(), "hello");
}

TEST(ZstringView, ConstructFromString)
{
    std::string text = "hello";
    zstring_view view = text;

    EXPECT_EQ(view.size(), text.size());
    EXPECT_EQ(view.data(), text.data());
    EXPECT_EQ(view.c_str(), text.c_str());
}

TEST(ZstringView, ConstructFromPointerAndLength)
{
    const char text[] = "hello";
    zstring_view view(text, 5);

    EXPECT_EQ(view.size(), 5);
    EXPECT_EQ(std::string_view(view), "hello");
    EXPECT_STREQ(view.c_str(), "hello");
}

TEST(ZstringView, ConvertsToStringView)
{
    zstring_view view = "hello";

    std::string_view string_view = view;

    EXPECT_EQ(string_view, "hello");
}

TEST(ZstringView, RemovePrefixPreservesNullTermination)
{
    zstring_view view = "hello";

    view.remove_prefix(2);

    EXPECT_EQ(std::string_view(view), "llo");
    EXPECT_STREQ(view.c_str(), "llo");
}

TEST(ZstringView, OneArgumentSubstrPreservesNullTermination)
{
    zstring_view view = "hello";

    zstring_view tail = view.substr(2);

    EXPECT_EQ(std::string_view(tail), "llo");
    EXPECT_STREQ(tail.c_str(), "llo");
}

TEST(ZstringView, TwoArgumentSubstrLosesNullTerminationGuarantee)
{
    zstring_view view = "hello";

    auto middle = view.substr(1, 3);

    static_assert(std::is_same_v<decltype(middle), std::string_view>);
    EXPECT_EQ(middle, "ell");
}

TEST(ZstringView, SupportsFormattingAndStreaming)
{
    zstring_view view = "hello";

    std::ostringstream out;
    out << view;

    EXPECT_EQ(std::format("{}", view), "hello");
    EXPECT_EQ(out.str(), "hello");
}

TEST(ZstringView, FindLocatesSubstringAndCharacter)
{
    zstring_view view = "hello world";

    EXPECT_EQ(view.find("world"), 6u);
    EXPECT_EQ(view.find('o'), 4u);
    EXPECT_EQ(view.find('o', 5), 7u);
    EXPECT_EQ(view.find("missing"), zstring_view::npos);
    EXPECT_EQ(view.find("lo wo", 0, 5), 3u);
}

TEST(ZstringView, StartsWithAndEndsWith)
{
    zstring_view view = "hello world";

    EXPECT_TRUE(view.starts_with("hello"));
    EXPECT_TRUE(view.starts_with('h'));
    EXPECT_TRUE(view.starts_with(std::string_view("hello")));
    EXPECT_FALSE(view.starts_with("world"));

    EXPECT_TRUE(view.ends_with("world"));
    EXPECT_TRUE(view.ends_with('d'));
    EXPECT_TRUE(view.ends_with(std::string_view("world")));
    EXPECT_FALSE(view.ends_with("hello"));
}

TEST(ZstringView, CompareMatchesStringViewSemantics)
{
    zstring_view a = "abc";
    zstring_view b = "abd";

    EXPECT_EQ(a.compare("abc"), 0);
    EXPECT_LT(a.compare(b), 0);
    EXPECT_GT(b.compare(a), 0);
}

TEST(ZstringView, EqualityBetweenZstringViews)
{
    zstring_view a = "hello";
    zstring_view b = "hello";
    zstring_view c = "world";

    EXPECT_EQ(a, b);
    EXPECT_NE(a, c);
}

TEST(ZstringView, OrderingBetweenZstringViews)
{
    zstring_view a = "abc";
    zstring_view b = "abd";

    EXPECT_LT(a, b);
    EXPECT_LE(a, b);
    EXPECT_GT(b, a);
    EXPECT_GE(b, a);
    EXPECT_EQ((a <=> b), std::strong_ordering::less);
}

TEST(ZstringView, ComparesWithStringView)
{
    zstring_view view = "hello";
    std::string_view sv = "hello";

    EXPECT_TRUE(view == sv);
    EXPECT_TRUE(sv == view);
    EXPECT_FALSE(view != sv);
}

TEST(ZstringView, ComparesWithCStringLiteral)
{
    zstring_view view = "hello";

    EXPECT_TRUE(view == "hello");
    EXPECT_FALSE(view == "world");
}

TEST(ZstringView, AtThrowsOnOutOfRange)
{
    zstring_view view = "hello";

    EXPECT_EQ(view.at(0), 'h');
    EXPECT_EQ(view.at(4), 'o');
    EXPECT_THROW((void) view.at(5), std::out_of_range);
    EXPECT_THROW((void) view.at(100), std::out_of_range);
}

TEST(ZstringView, SubstrThrowsWhenPosExceedsSize)
{
    zstring_view view = "hello";

    EXPECT_NO_THROW((void) view.substr(5));
    EXPECT_THROW((void) view.substr(6), std::out_of_range);
}

TEST(ZstringView, HashMatchesStringView)
{
    zstring_view view = "hello world";
    std::string_view sv = "hello world";

    EXPECT_EQ(std::hash<zstring_view> {}(view), std::hash<std::string_view> {}(sv));
}

TEST(ZstringView, WorksAsUnorderedMapKey)
{
    std::unordered_map<zstring_view, int> map;
    map.emplace("one", 1);
    map.emplace("two", 2);

    ASSERT_EQ(map.size(), 2u);
    EXPECT_EQ(map.at("one"), 1);
    EXPECT_EQ(map.at("two"), 2);
    EXPECT_EQ(map.find("missing"), map.end());
}
