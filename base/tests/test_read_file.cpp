#include <filesystem>
#include <fstream>
#include <string>

#include <gtest/gtest.h>

#include "nio/core/error.hpp"
#include "nio/core/system/read_file.hpp"
#include "utils/process_id.hpp"

using namespace nio;

namespace
{

struct temp_file
{
    explicit temp_file(const std::string& content)
        : path(std::filesystem::temp_directory_path() / ("nio_read_file_" + std::to_string(utils::process_id())))
    {
        std::ofstream(path, std::ios::binary) << content;
    }

    ~temp_file() { std::filesystem::remove(path); }

    std::filesystem::path path;
};

}

TEST(ReadFile, ReadsTheWholeFile)
{
    const std::string content(100000, 'x');
    temp_file file(content);
    EXPECT_EQ(core::read_file(file.path.string()), content);
}

TEST(ReadFile, ThrowsOverTheLimit)
{
    temp_file file("12345");
    EXPECT_EQ(core::read_file(file.path.string(), 5), "12345");
    EXPECT_THROW((void) core::read_file(file.path.string(), 4), core::error);
}

TEST(ReadFile, ThrowsForAMissingFile)
{
    EXPECT_THROW((void) core::read_file("/nonexistent/nio_read_file"), core::error);
}

#ifdef __linux__
// A file of /proc reports the size 0: it is read to the end anyway
TEST(ReadFile, ReadsProcFiles)
{
    EXPECT_EQ(core::read_file("/proc/sys/kernel/ostype"), "Linux\n");
}
#endif
