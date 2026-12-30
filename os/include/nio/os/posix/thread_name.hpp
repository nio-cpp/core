#pragma once

#include <string>

#include <pthread.h>

#include "nio/core/invariant.hpp"

namespace nio::os::posix
{

inline std::string get_current_thread_name()
{
    char name[16];
    pthread_getname_np(pthread_self(), name, sizeof(name));
    return std::string(name);
}

// the system keeps 15 characters, the rest is cut with a warning
template <typename... Args>
inline void set_current_thread_name(std::format_string<Args...> fmt, Args&&... args)
{
    std::string name = std::format(fmt, std::forward<Args>(args)...);
    if (name.size() > 15) {
        NIO_LOG_WARN("set_current_thread_name() cut `{}` to `{}`", name, std::string_view(name.data(), 15));
        name.resize(15);
    }
    pthread_setname_np(pthread_self(), name.data());
}

}
