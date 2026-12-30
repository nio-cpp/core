#include "nio/os/win/scoped_socket.hpp"

#include <windows.h>

namespace nio::os::win
{

static_assert(INVALID_SOCKET == static_cast<SOCKET>(scoped_socket::invalid_v));

void scoped_socket::reset() noexcept
{
    if (has_value()) {
        closesocket(extract());
    }
}

}
