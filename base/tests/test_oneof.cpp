#include <concepts>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>

#include <nio/core/meta/oneof.hpp>

#include <gtest/gtest.h>

namespace
{

struct Ok
{
    bool operator==(const Ok&) const = default;
};

struct Found
{
    std::optional<std::string> name;

    bool operator==(const Found&) const = default;
};

struct Error
{
    std::optional<std::string> msg;

    bool operator==(const Error&) const = default;
};

enum struct Status
{
    Ok,
    Found,
    Error,
    TooMany, // deliberately outside the variant's range below -- for the out-of-range test
};

enum struct BadStatus
{
    Ok,
};

struct Result
{
    std::variant<Ok, Found, Error> oneof_value;
    static constexpr std::string_view discriminator = "status";

    Status type() const
    {
        return static_cast<Status>(oneof_value.index());
    }

    bool operator==(const Result&) const = default;
};

}

namespace nio::core
{
template <>
struct enum_parser<Status>
{
    static std::optional<Status> parse(std::string_view s)
    {
        if (s == "OK")
            return Status::Ok;
        if (s == "FOUND")
            return Status::Found;
        if (s == "ERROR")
            return Status::Error;
        if (s == "TOO_MANY")
            return Status::TooMany;
        return std::nullopt;
    }
};

template <>
struct enum_parser<BadStatus>
{
    static BadStatus parse(std::string_view)
    {
        return BadStatus::Ok;
    }
};
}

using namespace nio::core;

static_assert(oneof<Result>);
static_assert(enum_parsable<Status>);
static_assert(!enum_parsable<BadStatus>);

TEST(EmplaceByDiscriminator, EmplacesMatchingAlternative)
{
    Result r;
    emplace_by_discriminator<Status>("FOUND", r.oneof_value, [](auto& v) {
        if constexpr (std::same_as<std::decay_t<decltype(v)>, Found>) {
            v.name = "eicar";
        }
    });
    ASSERT_TRUE(std::holds_alternative<Found>(r.oneof_value));
    EXPECT_EQ(std::get<Found>(r.oneof_value).name, "eicar");
}

TEST(EmplaceByDiscriminator, VisitsFirstAlternative)
{
    Result r;
    bool visited = false;
    emplace_by_discriminator<Status>("OK", r.oneof_value, [&](auto&) {
        visited = true;
    });
    EXPECT_TRUE(visited);
    EXPECT_TRUE(std::holds_alternative<Ok>(r.oneof_value));
}

TEST(EmplaceByDiscriminator, UnknownStringThrowsByDefault)
{
    Result r;
    EXPECT_THROW(
        emplace_by_discriminator<Status>("WAT", r.oneof_value, [](auto&) {}),
        error);
}

TEST(EmplaceByDiscriminator, EnumOutOfVariantRangeThrowsInsteadOfUb)
{
    Result r;
    EXPECT_THROW(
        emplace_by_discriminator<Status>("TOO_MANY", r.oneof_value, [](auto&) {}),
        error);
}

TEST(EmplaceByDiscriminator, CustomErrorHandlerIsCalledInsteadOfThrowing)
{
    Result r;
    std::string got;
    emplace_by_discriminator<Status>(
        "WAT", r.oneof_value, [](auto&) {}, [&](std::string_view s) { got = s; });
    EXPECT_EQ(got, "WAT");
}

TEST(EmplaceByDiscriminator, CustomErrorHandlerIsCalledForOutOfRangeToo)
{
    Result r;
    std::string got;
    emplace_by_discriminator<Status>(
        "TOO_MANY", r.oneof_value, [](auto&) {}, [&](std::string_view s) { got = s; });
    EXPECT_EQ(got, "TOO_MANY");
}
