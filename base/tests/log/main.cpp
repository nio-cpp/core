#include <nio/core/log/backend.hpp>
#include <nio/core/log/config.hpp>

#include <gtest/gtest.h>

int main(int argc, char **argv)
{
    nio::core::log::set_direct_sink_fn(nio::core::log::sink::std_out_colored);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
