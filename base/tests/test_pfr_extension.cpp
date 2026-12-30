#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "nio/core/meta/matcher.hpp"
#include "nio/core/meta/pfr_extension.hpp"

using namespace nio::core;

namespace test_visit
{

struct Sample
{
    int id;
    std::string name;
    bool active;
};

TEST(VisitObjectTest, VisitAllFieldsWithValues)
{
    Sample s { 42, "hello", true };

    std::vector<std::pair<size_t, std::string_view>> visited;

    auto check_value = matcher {
        [](int v) { EXPECT_EQ(v, 42); },
        [](const std::string& v) { EXPECT_EQ(v, "hello"); },
        [](bool v) { EXPECT_TRUE(v); }
    };

    visit_object(s, [&]<typename Info>(auto&& field) {
        visited.emplace_back(Info::index, Info::name);
        check_value(field);
    });

    ASSERT_EQ(visited.size(), 3);

    auto [i0, n0] = visited[0];
    auto [i1, n1] = visited[1];
    auto [i2, n2] = visited[2];

    EXPECT_EQ(i0, 0u);
    EXPECT_EQ(n0, "id");

    EXPECT_EQ(i1, 1u);
    EXPECT_EQ(n1, "name");

    EXPECT_EQ(i2, 2u);
    EXPECT_EQ(n2, "active");
}

TEST(VisitStructTest, VisitMetadataOnly)
{
    std::vector<std::pair<size_t, std::string_view>> visited;

    visit_struct<Sample>([&]<typename Info>() {
        visited.emplace_back(Info::index, Info::name);
    });

    ASSERT_EQ(visited.size(), 3);

    auto [i0, n0] = visited[0];
    auto [i1, n1] = visited[1];
    auto [i2, n2] = visited[2];

    EXPECT_EQ(i0, 0u);
    EXPECT_EQ(n0, "id");

    EXPECT_EQ(i1, 1u);
    EXPECT_EQ(n1, "name");

    EXPECT_EQ(i2, 2u);
    EXPECT_EQ(n2, "active");
}

TEST(VisitObjectFieldTest, AllFieldsByName)
{
    Sample s { 10, "text", true };

    struct Expected
    {
        std::string_view name;
        std::string expected_str;
    };

    std::vector<Expected> fields = {
        { "id", "id: 10" },
        { "name", "name: text" },
        { "active", "active: 1" }
    };

    for (const auto& [field_name, expected] : fields) {
        std::string result;

        visit_object_field(s, field_name, [&]<typename Info>(auto&& field) {
                    auto format = matcher{
                        [&](int v) {
                            result = std::string{Info::name} + ": " + std::to_string(v);
                        },
                        [&](bool v) {
                            result = std::string{Info::name} + ": " + (v ? "1" : "0");
                        },
                        [&](const std::string& v) {
                            result = std::string{Info::name} + ": " + v;
                        }
                    };
                    format(field); }, [&] { FAIL() << "Field not found: " << field_name; });

        EXPECT_EQ(result, expected);
    }
}

TEST(VisitObjectFieldTest, FieldNotFound)
{
    Sample s {};
    bool fallback_called = false;

    visit_object_field(s, "no_such_field", [&]<typename Info>(auto&&) { FAIL() << "Unexpected field match"; }, [&] { fallback_called = true; });

    EXPECT_TRUE(fallback_called);
}

TEST(VisitStructFieldTest, MetadataFound)
{
    std::optional<std::pair<size_t, std::string_view>> info;

    visit_struct_field<Sample>("active", [&]<typename Info>() { info = { Info::index, Info::name }; }, [&] { FAIL() << "Field not found"; });

    ASSERT_TRUE(info.has_value());
    EXPECT_EQ(info->first, 2u);
    EXPECT_EQ(info->second, "active");
}

TEST(VisitStructFieldTest, MetadataNotFound)
{
    bool fallback = false;

    visit_struct_field<Sample>("nonexistent", [&]<typename Info>() { FAIL() << "Unexpected match"; }, [&] { fallback = true; });

    EXPECT_TRUE(fallback);
}

TEST(VisitObjectTest, TruncatedVisit)
{
    Sample s { 42, "truncated", true };

    std::vector<std::pair<size_t, std::string_view>> visited;
    std::vector<std::string> values;

    auto format = matcher {
        [&](int v) { values.push_back(std::to_string(v)); },
        [&](const std::string& v) { values.push_back(v); },
        [&](bool v) { values.push_back(v ? "1" : "0"); }
    };

    visit_object<2>(s, [&]<typename Info>(auto&& field) {
        visited.emplace_back(Info::index, Info::name);
        format(field);
    });

    ASSERT_EQ(visited.size(), 2);
    ASSERT_EQ(values.size(), 2);

    EXPECT_EQ(visited[0].second, "id");
    EXPECT_EQ(values[0], "42");

    EXPECT_EQ(visited[1].second, "name");
    EXPECT_EQ(values[1], "truncated");
}

TEST(VisitStructTest, TruncatedMetadata)
{
    std::vector<std::pair<size_t, std::string_view>> visited;

    visit_struct<Sample, 1>([&]<typename Info>() {
        visited.emplace_back(Info::index, Info::name);
    });

    ASSERT_EQ(visited.size(), 1);
    EXPECT_EQ(visited[0].first, 0u);
    EXPECT_EQ(visited[0].second, "id");
}

} // namespace test_visit
