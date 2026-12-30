#include "nio/os/win/scoped_handle.hpp"

#include <windows.h>

namespace nio::os::win
{

void scoped_handle::reset() noexcept
{
    if (has_value()) {
        CloseHandle(extract());
    }
}

}
