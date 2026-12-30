#include <optional>
#include <string>
#include <type_traits>
#include <unordered_set>

#include <nio/core/meta/hash.hpp>
#include <nio/core/meta/required_optional.hpp>
#include <nio/core/meta/traits.hpp>

#include <gtest/gtest.h>

namespace
{

using nio::core::required_optional;

TEST(RequiredOptional, IsNotAnAggregate)
{
    static_assert(!nio::core::aggregate<required_optional<std::string>>);
    static_assert(std::is_base_of_v<std::optional<std::string>, required_optional<std::string>>);
}

TEST(RequiredOptional, ConstructsAndAssignsLikeOptional)
{
    required_optional<std::string> empty;
    required_optional<std::string> from_nullopt = std::nullopt;
    required_optional<std::string> from_value = std::string("a");
    required_optional<std::string> from_optional = std::optional<std::string>("b");

    EXPECT_EQ(empty, std::nullopt);
    EXPECT_EQ(from_nullopt, std::nullopt);
    EXPECT_EQ(from_value, std::optional<std::string>("a"));
    EXPECT_EQ(from_optional, std::optional<std::string>("b"));

    from_value = std::nullopt;
    from_optional = std::string("c");
    EXPECT_EQ(from_value, std::nullopt);
    EXPECT_EQ(from_optional, std::optional<std::string>("c"));
}

// through arguments, so that the analyzer does not fold the comparison of constants
template <typename L, typename R>
bool equal(const L& lhs, const R& rhs)
{
    return lhs == rhs;
}

template <typename L, typename R>
bool not_equal(const L& lhs, const R& rhs)
{
    return lhs != rhs;
}

using str = std::string;
using opt = std::optional<std::string>;
using req = required_optional<std::string>;

TEST(RequiredOptional, ComparesWithRequiredOptional)
{
    EXPECT_TRUE(equal(req("a"), req("a")));
    EXPECT_FALSE(equal(req("a"), req("b")));
    EXPECT_FALSE(equal(req("a"), req()));
    EXPECT_FALSE(equal(req(), req("a")));
    EXPECT_TRUE(equal(req(), req()));

    EXPECT_FALSE(not_equal(req("a"), req("a")));
    EXPECT_TRUE(not_equal(req("a"), req("b")));
    EXPECT_TRUE(not_equal(req("a"), req()));
    EXPECT_TRUE(not_equal(req(), req("a")));
    EXPECT_FALSE(not_equal(req(), req()));
}

// NOTE: two empty ones, required_optional and std::optional, are not equal: std::optional takes the other one as a value
TEST(RequiredOptional, ComparesWithOptional)
{
    EXPECT_TRUE(equal(req("a"), opt("a")));
    EXPECT_TRUE(equal(opt("a"), req("a")));
    EXPECT_FALSE(equal(req("a"), opt("b")));
    EXPECT_FALSE(equal(opt("b"), req("a")));
    EXPECT_FALSE(equal(req("a"), opt()));
    EXPECT_FALSE(equal(opt(), req("a")));

    EXPECT_FALSE(not_equal(req("a"), opt("a")));
    EXPECT_FALSE(not_equal(opt("a"), req("a")));
    EXPECT_TRUE(not_equal(req("a"), opt("b")));
    EXPECT_TRUE(not_equal(opt("b"), req("a")));
    EXPECT_TRUE(not_equal(req("a"), opt()));
    EXPECT_TRUE(not_equal(opt(), req("a")));
}

TEST(RequiredOptional, ComparesWithNullopt)
{
    EXPECT_TRUE(equal(req(), std::nullopt));
    EXPECT_TRUE(equal(std::nullopt, req()));
    EXPECT_FALSE(equal(req("a"), std::nullopt));
    EXPECT_FALSE(equal(std::nullopt, req("a")));

    EXPECT_FALSE(not_equal(req(), std::nullopt));
    EXPECT_FALSE(not_equal(std::nullopt, req()));
    EXPECT_TRUE(not_equal(req("a"), std::nullopt));
    EXPECT_TRUE(not_equal(std::nullopt, req("a")));
}

TEST(RequiredOptional, ComparesWithValue)
{
    EXPECT_TRUE(equal(req("a"), str("a")));
    EXPECT_TRUE(equal(str("a"), req("a")));
    EXPECT_FALSE(equal(req("a"), str("b")));
    EXPECT_FALSE(equal(str("b"), req("a")));
    EXPECT_FALSE(equal(req(), str("a")));
    EXPECT_FALSE(equal(str("a"), req()));

    EXPECT_FALSE(not_equal(req("a"), str("a")));
    EXPECT_FALSE(not_equal(str("a"), req("a")));
    EXPECT_TRUE(not_equal(req("a"), str("b")));
    EXPECT_TRUE(not_equal(str("b"), req("a")));
    EXPECT_TRUE(not_equal(req(), str("a")));
    EXPECT_TRUE(not_equal(str("a"), req()));
}

TEST(RequiredOptional, HashesLikeOptional)
{
    EXPECT_EQ(std::hash<req> {}(req("a")), std::hash<opt> {}(opt("a")));
    EXPECT_EQ(std::hash<req> {}(req()), std::hash<opt> {}(opt()));
    EXPECT_NE(std::hash<req> {}(req("a")), std::hash<req> {}(req("b")));
}

TEST(RequiredOptional, KeyOfUnorderedSet)
{
    std::unordered_set<req> set;
    const req a("a");
    const req empty;
    for (int i = 0; i < 2; ++i) {
        set.insert(a);
        set.insert(empty);
    }
    EXPECT_EQ(set.size(), 2u);
    EXPECT_TRUE(set.contains(req("a")));
    EXPECT_TRUE(set.contains(req()));
    EXPECT_FALSE(set.contains(req("b")));
}

TEST(RequiredOptional, HashesAsFieldOfAnAggregate)
{
    struct request_t
    {
        req token;
        int id;
    };
    EXPECT_EQ(std::hash<request_t> {}({ .token = req("t"), .id = 1 }), std::hash<request_t> {}({ .token = req("t"), .id = 1 }));
    EXPECT_NE(std::hash<request_t> {}({ .token = req("t"), .id = 1 }), std::hash<request_t> {}({ .token = req(), .id = 1 }));
}

TEST(RequiredOptional, DesignatedInitializerOfAnAggregate)
{
    struct request_t
    {
        required_optional<std::string> token;
        std::string domain;

        bool operator==(const request_t&) const = default;
    };
    request_t request { .token = std::nullopt, .domain = "corp" };
    EXPECT_FALSE(request.token.has_value());
    request = { .token = std::string("t"), .domain = "corp" };
    EXPECT_EQ(request, (request_t { .token = std::string("t"), .domain = "corp" }));
}

} // namespace
