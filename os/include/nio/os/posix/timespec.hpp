#pragma once

#include <chrono>
#include <ctime>
#include <limits>

#include "nio/core/invariant.hpp"

namespace nio::os::posix
{

// a wait longer than time_t holds is cut to it
// Precondition: ns >= 0
inline timespec to_timespec(std::chrono::nanoseconds ns) noexcept
{
    NIO_INVARIANT(ns.count() >= 0);
    auto s = std::chrono::duration_cast<std::chrono::seconds>(ns);
    timespec ts {};
    if (s.count() > std::numeric_limits<time_t>::max()) {
        ts.tv_sec = std::numeric_limits<time_t>::max();
        return ts;
    }
    ts.tv_sec = static_cast<time_t>(s.count());
    ts.tv_nsec = static_cast<long>((ns - s).count());
    return ts;
}

}
