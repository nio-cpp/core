#pragma once

#include <utility>

namespace nio::os::posix
{

struct [[nodiscard("Ignored scoped_fd: close will exec immediately, not at scope exit")]] scoped_fd
{
    scoped_fd() = default;
    explicit scoped_fd(int fd) noexcept
        : fd(fd)
    {
    }

    scoped_fd(const scoped_fd&) = delete;
    scoped_fd& operator=(const scoped_fd&) = delete;

    scoped_fd(scoped_fd&& other) noexcept
    {
        *this = std::move(other);
    }

    scoped_fd& operator=(scoped_fd&& other) noexcept
    {
        if (&other == this) {
            return *this;
        }
        reset();
        std::swap(fd, other.fd);
        return *this;
    }

    ~scoped_fd()
    {
        reset();
    }

    bool has_value() const noexcept
    {
        return fd != -1;
    }

    explicit operator bool() const noexcept
    {
        return has_value();
    }

    int get() const noexcept
    {
        return fd;
    }

    int extract() noexcept
    {
        return std::exchange(fd, -1);
    }

    void reset() noexcept;

protected:
    int fd = -1;
};

}
