#define NIO_LOG_TAG "logger_ref_tagged_tu"
#include <gtest/gtest.h>

#include "nio/core/log.hpp"

using namespace nio::core::log;

TEST(current_ref, with_nio_log_tag_resolves_to_that_tags_logger)
{
    set_log_level(level::info);
    set_direct_sink_fn(sink::std_out);

    current::set_log_level(level::warn);
    current::set_direct_sink_fn(sink::std_err);

    logger_ref ref = current::ref();

    EXPECT_EQ(ref.get_log_level(), level::warn);
    EXPECT_EQ(ref.get_direct_sink_fn(), sink::std_err);
    EXPECT_EQ(get_log_level(), level::info);
}
