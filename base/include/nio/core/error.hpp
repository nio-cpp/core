#pragma once

#include <format>
#include <stdexcept>
#include <utility>

namespace nio::core
{

struct error : std::runtime_error
{
    using std::runtime_error::runtime_error;

    template <typename... Args>
    error(std::format_string<Args...> fmt, Args&&... args)
        : std::runtime_error(std::format(fmt, std::forward<Args>(args)...)) // -V1067
    {
    }
};

} // nio::core
