#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "nio/core/log.hpp"

using namespace nio::core::log;

TEST(logger_ref, reads_and_writes_through_to_the_referenced_logger)
{
    logger<"logger_ref_tag">::set_log_level(level::warn);
    logger<"logger_ref_tag">::set_direct_sink_fn(sink::std_err);

    logger_ref ref = logger<"logger_ref_tag">::ref();

    EXPECT_EQ(ref.get_log_level(), level::warn);
    EXPECT_EQ(ref.get_direct_sink_fn(), sink::std_err);
    EXPECT_FALSE(ref.rt_should_log(level::info));
    EXPECT_TRUE(ref.rt_should_log(level::warn));

    ref.set_log_level(level::debug);
    ref.set_direct_sink_fn(sink::std_out);

    EXPECT_EQ(logger<"logger_ref_tag">::get_log_level(), level::debug);
    EXPECT_EQ(logger<"logger_ref_tag">::get_direct_sink_fn(), sink::std_out);
}

TEST(logger_ref, log_dispatches_to_the_referenced_sink)
{
    logger<"logger_ref_log_tag">::set_direct_sink_fn(sink::std_err);
    log(logger<"logger_ref_log_tag">::ref(), level::info, "hello {}", 1);
    SUCCEED();
}

namespace
{
std::vector<std::string> vlog_ref_sink_messages;

void vlog_ref_test_sink(level, std::string_view msg) noexcept
{
    vlog_ref_sink_messages.emplace_back(msg);
}
}

TEST(NIO_VLOG_REF, respects_the_referenced_loggers_level_and_sink)
{
    logger<"vlog_ref_tag">::set_direct_sink_fn(vlog_ref_test_sink);
    logger<"vlog_ref_tag">::set_log_level(level::warn);
    logger_ref ref = logger<"vlog_ref_tag">::ref();

    vlog_ref_sink_messages.clear();
    NIO_LOG_INFO_REF(ref, "filtered out, x={}", 1);
    EXPECT_TRUE(vlog_ref_sink_messages.empty());

    NIO_LOG_WARN_REF(ref, "passes through, x={}", 2);
    ASSERT_EQ(vlog_ref_sink_messages.size(), 1u);
    EXPECT_TRUE(vlog_ref_sink_messages[0].ends_with("passes through, x=2"));
}

TEST(current_ref, without_nio_log_tag_resolves_to_the_global_logger)
{
    set_log_level(level::warn);
    set_direct_sink_fn(sink::std_err);

    logger_ref ref = current::ref();

    EXPECT_EQ(ref.get_log_level(), level::warn);
    EXPECT_EQ(ref.get_direct_sink_fn(), sink::std_err);
}
