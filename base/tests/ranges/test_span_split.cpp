#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "nio/core/ranges/span_split.hpp"

using namespace nio::core;

TEST(SpanSplit, SplitEmptyRange)
{
    std::vector<int> data;
    std::vector<std::pair<int*, size_t>> result;
    for (std::span<int> chunk : span_split_view(data, 0))
        result.emplace_back(chunk.data(), chunk.size());

    std::vector<std::pair<int*, size_t>> expected = {};
    EXPECT_EQ(result, expected);
}

TEST(SpanSplit, SplitBasicFunctionality)
{
    std::vector<int> data = { 1, 2, 3, 2, 4 };
    std::vector<std::pair<int*, size_t>> result;
    for (std::span<int> chunk : span_split_view(data, 2))
        result.emplace_back(chunk.data(), chunk.size());

    std::vector<std::pair<int*, size_t>> expected = {
        { &data[0], 1 }, { &data[2], 1 }, { &data[4], 1 }
    };
    EXPECT_EQ(result, expected);
}

TEST(SpanSplit, EndIteratorBehavior)
{
    std::vector<int> data = { 1, 2, 3 };
    std::vector<std::pair<int*, size_t>> result;
    for (std::span<int> chunk : span_split_view(data, 2))
        result.emplace_back(chunk.data(), chunk.size());

    std::vector<std::pair<int*, size_t>> expected = {
        { &data[0], 1 }, { &data[2], 1 }
    };
    EXPECT_EQ(result, expected);
}

TEST(SpanSplit, BorrowedRangeForTrivialSeparator)
{
    std::vector<int> data = { 1, 2, 3 };
    using view_t = span_split_view<std::vector<int>, int>;
    static_assert(std::ranges::borrowed_range<view_t>, "Separator is trivially copyable, range should be borrowed");

    typename view_t::iterator it;
    typename view_t::iterator end;
    {
        view_t view(data, 2);
        it = view.begin();
        end = view.end();
    }

    std::vector<std::pair<int*, size_t>> result;
    for (; it != end; ++it) {
        std::span<int> chunk = *it;
        result.emplace_back(chunk.data(), chunk.size());
    }

    std::vector<std::pair<int*, size_t>> expected = {
        { &data[0], 1 }, { &data[2], 1 }
    };
    EXPECT_EQ(result, expected);
}

TEST(SpanSplit, MutableSpanModification)
{
    std::vector<int> data = { 1, 2, 3, 2, 4 };
    for (std::span<int> chunk : span_split_view<std::vector<int>, int>(data, 2))
        for (size_t i = 0; i < chunk.size(); ++i)
            chunk[i] += 10;

    std::vector<int> expected = { 11, 2, 13, 2, 14 };
    EXPECT_EQ(data, expected);
}

TEST(SpanSplit, ConsecutiveSeparators)
{
    std::vector<int> data = { 1, 2, 2, 3, 2, 2, 4 };
    std::vector<std::pair<int*, size_t>> result;
    for (std::span<int> chunk : span_split_view<std::vector<int>, int>(data, 2))
        result.emplace_back(chunk.data(), chunk.size());

    std::vector<std::pair<int*, size_t>> expected = {
        { &data[0], 1 },
        { &data[2], 0 },
        { &data[3], 1 },
        { &data[5], 0 },
        { &data[6], 1 },
    };
    EXPECT_EQ(result, expected);
}

TEST(SpanSplit, SplitStringView)
{
    std::string data = "abcbd";
    char sep = 'b';
    std::vector<std::pair<char*, size_t>> result;
    for (std::span<char> chunk : span_split_view<std::string, char>(data, sep))
        result.emplace_back(chunk.data(), chunk.size());

    std::vector<std::pair<char*, size_t>> expected = {
        { &data[0], 1 },
        { &data[2], 1 },
        { &data[4], 1 },
    };
    EXPECT_EQ(result, expected);
}

TEST(SpanSplit, ConstRange)
{
    std::string_view data = "abcbd";
    std::vector<std::pair<const char*, size_t>> result;
    for (std::span<const char> chunk : span_split_view(data, 'b'))
        result.emplace_back(chunk.data(), chunk.size());

    std::vector<std::pair<const char*, size_t>> expected = {
        { data.data() + 0, 1 },
        { data.data() + 2, 1 },
        { data.data() + 4, 1 },
    };
    EXPECT_EQ(result, expected);
}

TEST(SpanSplit, LeadingSeparatorGivesLeadingEmptyChunk)
{
    std::vector<int> data = { 2, 1 };
    std::vector<std::pair<int*, size_t>> result;
    for (std::span<int> chunk : span_split_view(data, 2))
        result.emplace_back(chunk.data(), chunk.size());

    std::vector<std::pair<int*, size_t>> expected = {
        { &data[0], 0 }, { &data[1], 1 }
    };
    EXPECT_EQ(result, expected);
}

// Same as std::views::split.
TEST(SpanSplit, TrailingSeparatorGivesTrailingEmptyChunk)
{
    std::vector<int> data = { 1, 2 };
    std::vector<std::pair<int*, size_t>> result;
    for (std::span<int> chunk : span_split_view(data, 2))
        result.emplace_back(chunk.data(), chunk.size());

    std::vector<std::pair<int*, size_t>> expected = {
        { &data[0], 1 }, { data.data() + data.size(), 0 }
    };
    EXPECT_EQ(result, expected);
}

TEST(SpanSplit, ConsecutiveSeparatorsAtEnd)
{
    std::vector<int> data = { 1, 2, 2 };
    std::vector<std::pair<int*, size_t>> result;
    for (std::span<int> chunk : span_split_view(data, 2))
        result.emplace_back(chunk.data(), chunk.size());

    std::vector<std::pair<int*, size_t>> expected = {
        { &data[0], 1 }, { &data[2], 0 }, { data.data() + data.size(), 0 }
    };
    EXPECT_EQ(result, expected);
}

// Without P2718 range-for lifetime extension (GCC < 15), an owning rvalue (e.g. std::vector)
// passed directly to a range-for would be destroyed before the loop body runs -- rejected.
// With it, the temporary lives through the whole loop, so it's accepted.
#if defined(__cpp_range_based_for) && __cpp_range_based_for >= 202211L
static_assert(std::constructible_from<span_split_view<std::vector<int>, int>, std::vector<int>, int>);
#else
static_assert(!std::constructible_from<span_split_view<std::vector<int>, int>, std::vector<int>, int>);
#endif
static_assert(std::constructible_from<span_split_view<std::span<int>, int>, std::span<int>, int>);
static_assert(std::constructible_from<span_split_view<std::string_view, char>, std::string_view, char>);

TEST(SpanSplit, BorrowedRvalueRange)
{
    std::vector<int> data = { 1, 2, 3, 2, 4 };
    std::vector<size_t> sizes;
    for (std::span<int> chunk : span_split_view(std::span(data), 2))
        sizes.push_back(chunk.size());

    std::vector<size_t> expected = { 1, 1, 1 };
    EXPECT_EQ(sizes, expected);
}

#if defined(__cpp_range_based_for) && __cpp_range_based_for >= 202211L
TEST(SpanSplit, OwningRvalueRangeExtendedByFor)
{
    std::vector<size_t> sizes;
    for (std::span<int> chunk : span_split_view(std::vector<int> { 1, 2, 3, 2, 4 }, 2))
        sizes.push_back(chunk.size());

    std::vector<size_t> expected = { 1, 1, 1 };
    EXPECT_EQ(sizes, expected);
}

TEST(SpanSplit, OwningRvalueRangePipeExtendedByFor)
{
    std::vector<size_t> sizes;
    for (std::span<int> chunk : std::vector<int> { 1, 2, 3, 2, 4 } | views::span_split(2))
        sizes.push_back(chunk.size());

    std::vector<size_t> expected = { 1, 1, 1 };
    EXPECT_EQ(sizes, expected);
}
#endif

TEST(SpanSplit, RangesFindIf)
{
    std::vector<int> data = { 1, 2, 3, 2, 4 };
    auto view = span_split_view(data, 2);
    auto it = std::ranges::find_if(view, [](std::span<int> chunk) {
        return chunk.size() == 1 && chunk[0] == 4;
    });

    EXPECT_EQ(it, std::ranges::next(view.begin(), 2));
}

TEST(SpanSplit, ComposesWithTransform)
{
    std::vector<int> data = { 1, 2, 3, 2, 4 };
    auto sizes = span_split_view(data, 2)
        | std::views::transform([](std::span<int> chunk) { return chunk.size(); })
        | std::ranges::to<std::vector<size_t>>();

    std::vector<size_t> expected = { 1, 1, 1 };
    EXPECT_EQ(sizes, expected);
}

struct MySep
{
    int val;
    ~MySep() {} // non-trivial destructor -> not trivially copyable, exercises the non-borrowed path
    friend bool operator==(const MySep& l, int r) noexcept { return r % l.val == 0; }
};

static_assert(!std::is_trivially_copyable_v<MySep>);
static_assert(!std::ranges::borrowed_range<span_split_view<std::vector<int>, MySep>>);
static_assert(std::forward_iterator<span_split_view<std::vector<int>, MySep>::iterator>);

TEST(LazySizedSplitView, NonTrivialSeparator)
{
    std::vector<int> data = { 1, 2, 3, 4, 5, 6, 7 };
    MySep sep { 2 };

    std::vector<std::pair<int*, size_t>> result;

    for (std::span<int> chunk : span_split_view(data, sep))
        result.emplace_back(chunk.data(), chunk.size());

    std::vector<std::pair<int*, size_t>> expected = {
        { &data[0], 1 },
        { &data[2], 1 },
        { &data[4], 1 },
        { &data[6], 1 },
    };
    EXPECT_EQ(result, expected);
}

TEST(LazySizedSplitView, NonTrivialSeparatorPipe)
{
    std::vector<int> data = { 1, 2, 3, 4, 5, 6, 7 };
    MySep sep { 2 };
    std::vector<std::pair<int*, size_t>> result;
    for (std::span<int> chunk : data | views::span_split(sep))
        result.emplace_back(chunk.data(), chunk.size());

    std::vector<std::pair<int*, size_t>> expected = {
        { &data[0], 1 },
        { &data[2], 1 },
        { &data[4], 1 },
        { &data[6], 1 },
    };

    EXPECT_EQ(result, expected);
}

TEST(LazySizedSplitView, RangesTo)
{
    std::vector<int> data = { 1, 2, 3, 4, 5, 6, 7 };
    MySep sep { 2 };
    auto result = data
        | views::span_split(sep)
        | std::ranges::to<std::vector<std::span<int>>>();

    std::vector<std::span<int>> expected = {
        { &data[0], 1 },
        { &data[2], 1 },
        { &data[4], 1 },
        { &data[6], 1 },
    };

    ASSERT_EQ(expected.size(), result.size());

    for (std::size_t i = 0; i < result.size(); i++) {
        ASSERT_EQ(result[i].data(), expected[i].data());
        ASSERT_EQ(result[i].size(), expected[i].size());
    }
}

TEST(LazySizedSplitView, NonTrivialSeparatorIteratorIsAssignable)
{
    std::vector<int> data = { 1, 2, 3, 4, 5, 6, 7 };
    MySep sep { 2 };
    span_split_view view(data, sep);

    using iterator = decltype(view)::iterator;
    iterator it = view.begin();
    iterator end;
    end = view.end(); // copy-assignment -- would fail to compile with a reference member

    std::vector<std::pair<int*, size_t>> result;
    for (; it != end; ++it) {
        std::span<int> chunk = *it;
        result.emplace_back(chunk.data(), chunk.size());
    }

    std::vector<std::pair<int*, size_t>> expected = {
        { &data[0], 1 },
        { &data[2], 1 },
        { &data[4], 1 },
        { &data[6], 1 },
    };
    EXPECT_EQ(result, expected);
}
