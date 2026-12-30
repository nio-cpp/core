// NIO_LOG_TAG is read only at the first inclusion of log.hpp (#pragma once): redefining the macro and including
// the header again leaves current_tag and current:: bound to the first value.
#define NIO_LOG_TAG "tag-one"
#include "nio/core/log.hpp"

#undef NIO_LOG_TAG
#define NIO_LOG_TAG "tag-two"

#include <gtest/gtest.h>

#include "nio/core/log.hpp"

using namespace nio::core::log;

TEST(current, nio_log_tag_is_fixed_at_the_first_include_not_the_latest_define)
{
    EXPECT_EQ(current_tag, "tag-one");

    current::set_log_level(level::warn);
    current::set_direct_sink_fn(sink::std_err);

    EXPECT_EQ(current::get_log_level(), level::warn);
    EXPECT_EQ(logger<"tag-one">::get_log_level(), level::warn);
    EXPECT_EQ(logger<"tag-one">::get_direct_sink_fn(), sink::std_err);

    EXPECT_EQ(logger<"tag-two">::get_log_level(), level::debug);
    EXPECT_EQ(logger<"tag-two">::get_direct_sink_fn(), sink::std_err_colored);
}
