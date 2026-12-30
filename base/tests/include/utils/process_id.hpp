#pragma once

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace utils
{

// getpid() of POSIX; the CRT of Windows has it as _getpid() and has no unistd.h
inline int process_id()
{
#ifdef _WIN32
    return ::_getpid();
#else
    return ::getpid();
#endif
}

}
