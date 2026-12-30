#pragma once

#include <cstdint>

#include <sys/eventfd.h>
#include <unistd.h>

#include "nio/os/posix/scoped_fd.hpp"

namespace nio::os::linux_lib
{

using os::posix::scoped_fd;

struct event_writer;

// An eventfd; make_writer() gives the side that signals it
struct event_reader
{
    event_reader() = default;
    explicit event_reader(scoped_fd fd) noexcept;

    event_reader(event_reader&&) = default;
    event_reader& operator=(event_reader&&) = default;

    static event_reader make();

    int fd() const noexcept;

    uint64_t read();

    void reset() noexcept;

    // NOTE: the writer must not outlive the reader
    event_writer make_writer() const noexcept;

private:
    scoped_fd fd_;
};

struct event_writer
{
    event_writer() = default;

    explicit event_writer(int fd) noexcept;

    void signal(uint64_t count = 1) const;

    int fd() const noexcept;

private:
    int fd_ = -1;
};

}
