#include <gtest/gtest.h>

#include "nio/core/log.hpp"

void configure_tag_a(); // test_logger_tag_a.cpp, compiled with NIO_LOG_TAG="tag-a"
void configure_tag_b(); // test_logger_tag_b.cpp, compiled with NIO_LOG_TAG="tag-b"

using namespace nio::core::log;

TEST(current_multi_tu, two_tus_with_different_nio_log_tag_stay_independent)
{
    configure_tag_a();
    configure_tag_b();

    EXPECT_EQ(logger<"tag-a">::get_log_level(), level::warn);
    EXPECT_EQ(logger<"tag-b">::get_log_level(), level::error);

    EXPECT_EQ(logger<"tag-a">::get_direct_sink_fn(), sink::std_err);
    EXPECT_EQ(logger<"tag-b">::get_direct_sink_fn(), sink::std_out);
}
