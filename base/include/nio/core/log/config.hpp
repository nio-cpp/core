#pragma once

#include <atomic>
#include <format>

#include "nio/core/log/backend.hpp"
#include "nio/core/log/common.hpp"
#include "nio/core/log/level.hpp"
#include "nio/core/meta/constexpr_string.hpp"

// Global runtime configuration of the logger.
//
// The settings are kept in relaxed atomics: a change becomes visible to other threads eventually, without
// synchronization guarantees. A sink function set to nullptr fails on the first log call: filter by level instead.
//
// NIO_MIN_LOG_LEVEL strips the lower levels at compile time, set_log_level() filters at run time,
// disable_logs() drops everything.
//
// Defaults: level debug, the sink writes colored lines to stderr, the thread file path is "{}.thread_log",
// the unite file path is "unite.log", the file mode is "a".
namespace nio::core::log
{

std::string get_file_mode();
std::string get_thread_file_path();
std::string get_unite_file_path();
std::string_view get_syslog_ident(); // defaults to the process name

void set_file_mode(std::string mode);
// must have {} for thread id
void set_thread_file_path(std::string path);
void set_unite_file_path(std::string path);
void set_syslog_ident(std::string ident); // used as APP-NAME by sink::syslog

struct logger_ref
{
    std::atomic<direct_sink_fn>* fn;
    std::atomic<level>* min_level;

    void set_direct_sink_fn(direct_sink_fn f) const noexcept { fn->store(f, std::memory_order::relaxed); }
    void set_log_level(level lvl) const noexcept { min_level->store(lvl, std::memory_order::relaxed); }
    direct_sink_fn get_direct_sink_fn() const noexcept { return fn->load(std::memory_order::relaxed); }
    level get_log_level() const noexcept { return min_level->load(std::memory_order::relaxed); }
    bool rt_should_log(level lvl) const noexcept { return min_level->load(std::memory_order::relaxed) <= lvl; }
};

// Per-Tag logger with its own sink_fn/min_level; logger<""> is global_logger.
template <ce_string Tag>
struct logger
{
    inline static std::atomic<direct_sink_fn> fn { sink::std_err_colored };
    inline static std::atomic<level> min_level { level::debug };

    static void set_direct_sink_fn(direct_sink_fn f) noexcept { fn.store(f, std::memory_order::relaxed); }
    static void set_log_level(level lvl) noexcept { min_level.store(lvl, std::memory_order::relaxed); }
    static direct_sink_fn get_direct_sink_fn() noexcept { return fn.load(std::memory_order::relaxed); }
    static level get_log_level() noexcept { return min_level.load(std::memory_order::relaxed); }
    static bool rt_should_log(level lvl) noexcept { return min_level.load(std::memory_order::relaxed) <= lvl; }

    template <typename... Args>
    static void log(level lvl, std::format_string<Args...> fmt, Args&&... args)
    {
        fn.load(std::memory_order::relaxed)(lvl, std::format(fmt, std::forward<Args>(args)...));
    }

    static logger_ref ref() noexcept { return { &fn, &min_level }; }
};

using global_logger = logger<ce_string {}>;

inline void set_direct_sink_fn(direct_sink_fn fn) noexcept
{
    global_logger::set_direct_sink_fn(fn);
}

inline void set_log_level(level lvl) noexcept
{
    global_logger::set_log_level(lvl);
}
inline void disable_logs() noexcept
{
    global_logger::set_log_level(level::_off);
}

inline direct_sink_fn get_direct_sink_fn() noexcept
{
    return global_logger::get_direct_sink_fn();
}
inline level get_log_level() noexcept
{
    return global_logger::get_log_level();
}

}

#ifndef NIO_MIN_LOG_LEVEL
#define NIO_MIN_LOG_LEVEL debug
#else
#endif
