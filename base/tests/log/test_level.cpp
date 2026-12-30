#include <gtest/gtest.h>

#include "nio/core/log.hpp"

using namespace nio::core::log;

TEST(level, rt_should_log_respects_the_global_level)
{
    set_log_level(level::warn);

    EXPECT_FALSE(rt_should_log(level::info));
    EXPECT_TRUE(rt_should_log(level::warn));
    EXPECT_TRUE(rt_should_log(level::error));
}

TEST(level, ordering_is_trace_to_fatal)
{
    EXPECT_LT(level::trace, level::debug);
    EXPECT_LT(level::debug, level::info);
    EXPECT_LT(level::info, level::warn);
    EXPECT_LT(level::warn, level::error);
    EXPECT_LT(level::error, level::fatal);
}
