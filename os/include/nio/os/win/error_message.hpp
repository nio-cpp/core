#pragma once

#include <string>

#include "nio/os/win/winsocket.hpp"

namespace nio::os::win
{

inline std::string FormatWinError(DWORD error)
{
    if (error == 0) {
        return "";
    }

    char buf[512];
    DWORD size = FormatMessageA(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL,
        error,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        buf,
        sizeof(buf),
        NULL);

    return std::string(buf, size);
}

inline std::string GetLastErrorAsString()
{
    return FormatWinError(GetLastError());
}

}
