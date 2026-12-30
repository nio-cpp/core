#include "nio/os/posix/file.hpp"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <format>
#include <string>

#include <fcntl.h>
#include <unistd.h>

#include <nio/core/error.hpp>

namespace nio::os::posix
{

scoped_fd make_temp_file(core::zstring_view dir, std::string_view prefix)
{
#ifdef O_TMPFILE
    int fd = ::open(dir.c_str(), O_TMPFILE | O_RDWR | O_CLOEXEC, 0600);
    if (fd >= 0) {
        return scoped_fd(fd);
    }
#endif

    std::string path = std::format("{}/{}-XXXXXX", std::string_view(dir), prefix);

// NOTE: bionic has mkostemp() only since API 23
#if defined(__linux__) && !(defined(__ANDROID__) && __ANDROID_API__ < 23)
    int file = ::mkostemp(path.data(), O_CLOEXEC);
#else
    int file = ::mkstemp(path.data());
    if (file >= 0) {
        ::fcntl(file, F_SETFD, FD_CLOEXEC);
    }
#endif
    if (file < 0) {
        throw core::error("mkostemp('{}') failed: {}", path, strerror(errno));
    }
    if (::unlink(path.c_str()) < 0) {
        ::close(file);
        throw core::error("unlink('{}') failed: {}", path, strerror(errno));
    }
    return scoped_fd(file);
}

void write_all(int fd, std::span<const std::byte> data, std::size_t max_chunk)
{
    std::size_t offset = 0;
    while (offset < data.size()) {
        const std::size_t to_write = std::min(data.size() - offset, max_chunk);
        const ssize_t written = ::write(fd, data.data() + offset, to_write);
        if (written < 0) {
            if (errno == EINTR) {
                continue;
            }
            throw core::error("write(fd={}) failed: {}", fd, strerror(errno));
        }
        if (written == 0) {
            throw core::error("write(fd={}) wrote 0 bytes of {} remaining", fd, data.size() - offset);
        }
        offset += static_cast<std::size_t>(written);
    }
}

} // namespace nio::os::posix
