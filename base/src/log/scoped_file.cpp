#include <cassert>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <utility>

#ifdef __linux__
#include <unistd.h>
#endif

#include "nio/core/log/scoped_file.hpp"

namespace nio::core::log::internal
{

scoped_file::scoped_file(FILE* file) noexcept
    : file(file)
{
    if (!file)
        std::terminate();
}

scoped_file::~scoped_file()
{
    reset();
}

scoped_file::operator bool() const noexcept
{
    return file != nullptr;
}

FILE* scoped_file::extract() noexcept
{
    return std::exchange(file, nullptr);
}

FILE* scoped_file::get() const noexcept
{
    return file;
}

void scoped_file::reset() noexcept
{
    if (file != nullptr) {
        ::fclose(file);
        file = nullptr;
    }
}

bool scoped_file::has_value() const noexcept
{
    return file != nullptr;
}

scoped_file& scoped_file::write(std::string_view data) noexcept
{
    assert(has_value());
    if (data.empty())
        return *this;
    fwrite(data.data(), data.size(), 1, file);
    return *this;
}

scoped_file& scoped_file::flush() noexcept
{
    assert(has_value());
    fflush(file);
    return *this;
}

#ifdef __linux__
scoped_file& scoped_file::sync() noexcept
{
    flush();
    int fd = fileno(file);
    fdatasync(fd);
    return *this;
}
#endif
}
