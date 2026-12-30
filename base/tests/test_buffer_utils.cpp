#include <algorithm>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "nio/core/memory/buffer_utils.hpp"

using namespace nio::core;

TEST(BufferUtils, AppendableBufferRefGrowsTheCallersVector)
{
    std::vector<std::byte> storage;
    appendable_buffer_ref out = storage;

    EXPECT_EQ(out.size(), 0u);
    out.resize(3);
    std::fill_n(out.data(), out.size(), std::byte { 7 });

    ASSERT_EQ(storage.size(), 3u);
    EXPECT_EQ(storage, std::vector<std::byte>(3, std::byte { 7 }));
    EXPECT_EQ(out.size(), 3u);
}
