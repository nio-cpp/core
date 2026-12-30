#define NIO_LOG_TAG "tag-b"
#include "nio/core/log.hpp"

void configure_tag_b()
{
    nio::core::log::current::set_log_level(nio::core::log::level::error);
    nio::core::log::current::set_direct_sink_fn(nio::core::log::sink::std_out);
}
