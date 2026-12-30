#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <exception>
#include <span>
#include <string>
#include <string_view>

#include "nio/core/log/level.hpp"
#include "nio/core/string/ansi_style.hpp"
#include "nio/core/time/timestamp.hpp"

namespace nio::core::log
{

using core::ts_t;

using direct_sink_fn = void (*)(level lvl, std::string_view str) noexcept;

// the line as the file sinks write it, '\n' included
void append_file_line(std::string& out, level lvl, ts_t time, std::string_view msg);

namespace internal
{
    inline constexpr std::string_view debug_color = NIO_ANSI_GREEN;
    inline constexpr std::string_view info_color = NIO_ANSI_BLUE;
    inline constexpr std::string_view warning_color = NIO_ANSI_YELLOW;
    inline constexpr std::string_view error_color = NIO_ANSI_RED;
    inline constexpr std::string_view fatal_color = NIO_ANSI_BRIGHT_RED NIO_ANSI_BOLD;
    inline constexpr std::string_view trace_color = NIO_ANSI_BRIGHT_CYAN;
    inline constexpr std::string_view reset_color = NIO_ANSI_RESET;

    constexpr std::string_view level_to_color(level lvl)
    {
        using enum level;
        switch (lvl) {
            case debug:
                return debug_color;
            case info:
                return info_color;
            case warn:
                return warning_color;
            case error:
                return error_color;
            case fatal:
                return fatal_color;
            case trace:
                return trace_color;
            case level::_off:
                return reset_color;
        }
        std::terminate();
    }

    // "[{stamp}]{prefix:<10} {msg}"
    inline constexpr std::size_t line_prefix_width = sizeof("[debug]   ") - 1;

    // The line without '\n': the colored one resets the color before it
    void append_line_body(std::string& out, level lvl, ts_t time, std::string_view msg);
}

}
