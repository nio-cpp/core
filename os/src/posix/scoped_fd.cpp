#include "nio/os/posix/scoped_fd.hpp"

#include <unistd.h>

#include "nio/core/invariant.hpp"

namespace nio::os::posix
{

void scoped_fd::reset() noexcept
{
    if (fd != -1) {
        NIO_INVARIANT(::close(fd) != -1);
        fd = -1;
    }
}

}
