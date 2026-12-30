#pragma once

#include <cerrno>
#include <cstring>
#include <format>
#include <string>

#include <fcntl.h>
#include <unistd.h>

#include <nio/core/error.hpp>
#include <nio/os/posix/scoped_fd.hpp>

namespace nio::os::linux_lib
{

// A new read-only descriptor of the same file (through /proc/self/fd): the file may be unnamed, as after O_TMPFILE
inline posix::scoped_fd reopen_read_only(int fd)
{
    const std::string path = std::format("/proc/self/fd/{}", fd);
    const int copy = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (copy < 0) {
        throw core::error("open('{}') failed: {}", path, strerror(errno));
    }
    return posix::scoped_fd(copy);
}

} // namespace nio::os::linux_lib
