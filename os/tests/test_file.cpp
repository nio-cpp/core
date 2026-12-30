#include <array>
#include <cstring>

#include <unistd.h>

#include <gtest/gtest.h>

#include "nio/os/posix/file.hpp"
#ifdef __linux__
#include "nio/os/linux_lib/reopen_read_only.hpp"
#endif

TEST(TempFile, WriteAndReadBack)
{
    auto file = nio::os::posix::make_temp_file("/tmp", "nio-test");
    ASSERT_TRUE(file);
    const std::array<std::byte, 5> data { std::byte { 'h' }, std::byte { 'e' }, std::byte { 'l' }, std::byte { 'l' }, std::byte { 'o' } };
    nio::os::posix::write_all(file.get(), data, 2);
#ifdef __linux__
    auto reader = nio::os::linux_lib::reopen_read_only(file.get());
    std::array<char, 8> buf {};
    EXPECT_EQ(::read(reader.get(), buf.data(), buf.size()), 5);
    EXPECT_EQ(std::memcmp(buf.data(), "hello", 5), 0);
#endif
}
