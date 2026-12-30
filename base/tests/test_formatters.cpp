#include <format>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <variant>
#include <vector>

#include <nio/core/meta/required_optional.hpp>
#include <nio/core/string/formatters.hpp>

#include <gtest/gtest.h>

struct TestAggregate
{
    int id;
    std::string name;

    friend bool operator==(const TestAggregate&, const TestAggregate&) = default;
};

enum class Color
{
    Red,
    Green,
    Blue
};

std::string to_string(Color c)
{
    switch (c) {
        case Color::Red:
            return "Red";
        case Color::Green:
            return "Green";
        case Color::Blue:
            return "Blue";
    }
    return "Unknown";
}

TEST(FormatterTest, AggregateFormatting)
{
    TestAggregate agg { 1, "test" };
    auto str = std::format("{}", agg);
    EXPECT_EQ(str, "(`id`: 1, `name`: test)");
}

TEST(FormatterTest, VariantFormatting)
{
    std::variant<int, TestAggregate> v = TestAggregate { 7, "foo" };
    auto str = std::format("{}", v);
    EXPECT_EQ(str, "(`TestAggregate`: (`id`: 7, `name`: foo))");
}

TEST(FormatterTest, ScopedEnumFormatting)
{
    auto str = std::format("{}", Color::Red);
    EXPECT_EQ(str, "Red");
}

TEST(FormatterTest, OptionalWithValueFormatting)
{
    std::optional<int> v = 42;
    auto str = std::format("{}", v);
    EXPECT_EQ(str, "42");
}

TEST(FormatterTest, OptionalNullFormatting)
{
    std::optional<int> v;
    auto str = std::format("{}", v);
    EXPECT_EQ(str, "(null)");
}

TEST(FormatterTest, RequiredOptionalWithValueFormatting)
{
    nio::core::required_optional<int> v = 42;
    EXPECT_EQ(std::format("{}", v), "42");
}

TEST(FormatterTest, RequiredOptionalNullFormatting)
{
    nio::core::required_optional<int> v;
    EXPECT_EQ(std::format("{}", v), "(null)");
}

#ifndef __cpp_lib_format_ranges

TEST(FormatterTest, RangeFormatting)
{
    std::vector<int> v = { 1, 2, 3 };
    auto str = std::format("{}", v);
    EXPECT_EQ(str, "[1, 2, 3]");
}

TEST(FormatterTest, EmptyRangeFormatting)
{
    std::vector<int> v = {};
    auto str = std::format("{}", v);
    EXPECT_EQ(str, "[]");
}

TEST(FormatterTest, PairFormatting)
{
    std::pair<const int, std::string> p { 1, "one" };
    auto str = std::format("{}", p);
    EXPECT_EQ(str, "(1 : one)");
}

TEST(FormatterTest, TupleFormatting)
{
    std::tuple<int, std::string, float> t { 1, "two", 3.5f };
    auto str = std::format("{}", t);
    EXPECT_EQ(str, "(1, two, 3.5)");
}

TEST(FormatterTest, MapFormatting)
{
    std::map<int, std::string> m { { 1, "a" }, { 2, "b" } };
    auto str = std::format("{}", m);
    EXPECT_EQ(str, "[(1 : a), (2 : b)]");
}

TEST(FormatterTest, Transform)
{
    namespace views = std::views;
    namespace ranges = std::ranges;

    std::vector<std::pair<bool, std::string>> test {
        { false, "RED" },
        { true, "GREEN" },
        { false, "BLUE" },
        { true, "BLACK" },
        { true, "WHITE" }
    };

    auto rng = ranges::iota_view(size_t(0), test.size())
        | views::filter([&](std::size_t idx) -> bool { return test[idx].first; })
        | views::transform([&](std::size_t idx) -> std::string_view { return test[idx].second; });

    auto str = std::format("{}", rng);
    EXPECT_EQ(str, R"(["GREEN", "BLACK", "WHITE"])");
}

#endif

namespace
{

struct counted
{
    int value = 0;
    std::size_t refs_ = 0;
};

void intrusive_ptr_add_ref(counted* p)
{
    ++p->refs_;
}

void intrusive_ptr_release(counted* p)
{
    if (--p->refs_ == 0)
        delete p;
}

}

template <>
struct std::formatter<counted> : std::formatter<int>
{
    auto format(const counted& c, auto& ctx) const { return std::formatter<int>::format(c.value, ctx); }
};

TEST(FormatterTest, IntrusivePtrFormatting)
{
    auto p = nio::core::make_intrusive<counted>(nio::core::add_ref, 7);
    EXPECT_EQ(std::format("{}", p), "7");
    EXPECT_EQ(std::format("{}", nio::core::intrusive_ptr<counted> {}), "(null)");
}
