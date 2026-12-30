#include <thread>
#include <vector>

#include <nio/core/sync/guarded.hpp>

#include <gtest/gtest.h>

#include "jthread.hpp"

TEST(Guarded, ThreadsChangeItOneAtATime)
{
    nio::core::guarded<std::vector<int>> v;
    {
        jthread a([&] {
            for (int i = 0; i < 1000; ++i) {
                v.lock()->push_back(1);
            }
        });
        jthread b([&] {
            for (int i = 0; i < 1000; ++i) {
                v.lock()->push_back(1);
            }
        });
    }
    EXPECT_EQ(*v.lock(), std::vector<int>(2000, 1));
}
