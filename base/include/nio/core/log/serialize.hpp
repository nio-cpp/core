#pragma once

#include <string_view>
#include <unordered_map>

#include "nio/core/log/backend.hpp"

namespace nio::core::log
{

inline const std::unordered_map<std::string_view, direct_sink_fn> map_sink {
    { "stdout", sink::std_out },
    { "stderr", sink::std_err },
    { "stdout-colored", sink::std_out_colored },
    { "stderr-colored", sink::std_err_colored },
#ifdef __unix__
    { "syslog", sink::syslog },
#endif
    { "per-thread-file", sink::per_thread_file },
    { "unite-file", sink::unite_file },
    { "per-thread-file-with-flush", sink::per_thread_file_with_flush },
    { "unite-file-with-flush", sink::unite_file_with_flush },
};

inline const std::unordered_map<std::string_view, level> map_level = {
    { "trace", level::trace },
    { "debug", level::debug },
    { "info", level::info },
    { "warn", level::warn },
    { "error", level::error },
    { "fatal", level::fatal },
    { "off", level::_off }
};

inline std::optional<level> to_level(std::string_view value)
{
    if (auto it = map_level.find(value); it != map_level.end()) {
        return it->second;
    }
    return std::nullopt;
}

inline direct_sink_fn to_sink_fn(std::string_view value)
{
    if (auto it = map_sink.find(value); it != map_sink.end()) {
        return it->second;
    }
    return nullptr;
}

}
