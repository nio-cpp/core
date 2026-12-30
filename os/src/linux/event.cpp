#include "nio/os/linux_lib/event.hpp"

#include <cerrno>
#include <cstring>

#include <nio/core/error.hpp>

namespace nio::os::linux_lib
{

event_reader event_reader::make()
{
    int fd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (fd == -1) {
        throw core::error("eventfd() failed: {}", strerror(errno));
    }
    return event_reader(scoped_fd(fd));
}

uint64_t event_reader::read()
{
    uint64_t val = 0;
    ssize_t n = ::read(fd_.get(), &val, sizeof(val));
    if (n == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0;
        }
        throw core::error("eventfd read failed: {}", strerror(errno));
    }
    return val;
}

void event_reader::reset() noexcept
{
    fd_.reset();
}

void event_writer::signal(uint64_t count) const
{
    uint64_t val = count;
    ssize_t n = ::write(fd_, &val, sizeof(val));
    if (n == -1 && errno != EAGAIN && errno != EWOULDBLOCK) {
        throw core::error("eventfd write failed: {}", strerror(errno));
    }
}

event_writer event_reader::make_writer() const noexcept
{
    return event_writer(fd_.get());
}

int event_reader::fd() const noexcept
{
    return fd_.get();
}

event_writer::event_writer(int fd) noexcept
    : fd_(fd)
{
}

int event_writer::fd() const noexcept
{
    return fd_;
}

event_reader::event_reader(scoped_fd fd) noexcept
    : fd_(std::move(fd))
{
}

}
