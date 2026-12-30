#include <gtest/gtest.h>

#include "nio/core/memory/secret.hpp"

TEST(Secret, WipeZeroesBytes)
{
    std::array<std::byte, 8> data {};
    data.fill(std::byte { 0x5a });
    nio::core::wipe(data);
    for (const auto b : data) {
        EXPECT_EQ(b, std::byte {});
    }
}

TEST(Secret, SecretIsUsedAsArray)
{
    nio::core::secret_t<4> key {};
    key[0] = std::byte { 1 };
    EXPECT_EQ(key.size(), 4U);
    EXPECT_EQ(key[0], std::byte { 1 });
}
