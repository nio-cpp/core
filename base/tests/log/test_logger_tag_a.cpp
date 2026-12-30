// Linked with test_logger_tag_b.cpp, which has another NIO_LOG_TAG: distinct tags must not be an ODR conflict.
// Asserts are in test_logger_multi_tu.cpp.
#define NIO_LOG_TAG "tag-a"
#include "nio/core/log.hpp"

void configure_tag_a()
{
    nio::core::log::current::set_log_level(nio::core::log::level::warn);
    nio::core::log::current::set_direct_sink_fn(nio::core::log::sink::std_err);
}
