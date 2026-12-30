#include <gtest/gtest.h>

#include "nio/core/log.hpp"

using namespace nio::core::log;

TEST(logger_tag, is_isolated_from_other_tags)
{
    logger<"logger_tag_a">::set_log_level(level::error);
    logger<"logger_tag_b">::set_log_level(level::trace);

    EXPECT_FALSE(logger<"logger_tag_a">::rt_should_log(level::debug));
    EXPECT_TRUE(logger<"logger_tag_b">::rt_should_log(level::debug));
}

TEST(logger_tag, sink_and_level_roundtrip)
{
    logger<"logger_tag_roundtrip">::set_direct_sink_fn(sink::std_err);
    logger<"logger_tag_roundtrip">::set_log_level(level::fatal);

    EXPECT_EQ(logger<"logger_tag_roundtrip">::get_direct_sink_fn(), sink::std_err);
    EXPECT_EQ(logger<"logger_tag_roundtrip">::get_log_level(), level::fatal);
}

TEST(current, without_nio_log_tag_set_and_get_go_through_the_global_logger)
{
    current::set_log_level(level::fatal);
    EXPECT_EQ(current::get_log_level(), level::fatal);
    EXPECT_EQ(get_log_level(), level::fatal);

    set_log_level(level::trace);
    EXPECT_EQ(current::get_log_level(), level::trace);

    current::set_direct_sink_fn(sink::std_err);
    EXPECT_EQ(current::get_direct_sink_fn(), sink::std_err);
    EXPECT_EQ(get_direct_sink_fn(), sink::std_err);

    set_direct_sink_fn(sink::std_out);
    EXPECT_EQ(current::get_direct_sink_fn(), sink::std_out);
}
