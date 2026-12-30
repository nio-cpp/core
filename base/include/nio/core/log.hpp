#pragma once

#include <atomic>
#include <format>

#include "nio/core/log/backend.hpp"
#include "nio/core/log/config.hpp"
#include "nio/core/meta/constexpr_string.hpp"

namespace nio::core::log
{

template <typename... Args>
void log(level lvl, std::format_string<Args...> fmt, Args&&... args)
{
    get_direct_sink_fn()(lvl, std::format(fmt, std::forward<Args>(args)...));
}

// Logs through a runtime logger_ref (see config.hpp) instead of the global state or a
// compile-time Tag.
template <typename... Args>
void log(logger_ref ref, level lvl, std::format_string<Args...> fmt, Args&&... args)
{
    ref.get_direct_sink_fn()(lvl, std::format(fmt, std::forward<Args>(args)...));
}

template <level LVL>
constexpr bool ct_should_log()
{
    return level::NIO_MIN_LOG_LEVEL <= LVL;
}

inline bool rt_should_log(level lvl)
{
    return get_log_level() <= lvl;
}

// static, not inline: NIO_LOG_TAG differs per TU, so an inline (externally-linked)
// variable here would violate the ODR - each TU's definition would have different
// tokens, and the linker is free to fold them all onto one TU's storage
#ifdef NIO_LOG_TAG
static constexpr ce_string current_tag = NIO_LOG_TAG;
#else
static constexpr ce_string current_tag {};
#endif

namespace current
{
    template <ce_string Tag = ::nio::core::log::current_tag>
    void set_direct_sink_fn(direct_sink_fn f) noexcept
    {
        logger<Tag>::set_direct_sink_fn(f);
    }

    template <ce_string Tag = ::nio::core::log::current_tag>
    direct_sink_fn get_direct_sink_fn() noexcept
    {
        return logger<Tag>::get_direct_sink_fn();
    }

    template <ce_string Tag = ::nio::core::log::current_tag>
    void set_log_level(level lvl) noexcept
    {
        logger<Tag>::set_log_level(lvl);
    }

    template <ce_string Tag = ::nio::core::log::current_tag>
    level get_log_level() noexcept
    {
        return logger<Tag>::get_log_level();
    }

    template <ce_string Tag = ::nio::core::log::current_tag>
    bool rt_should_log(level lvl) noexcept
    {
        return logger<Tag>::rt_should_log(lvl);
    }

    template <ce_string Tag = ::nio::core::log::current_tag, typename... Args>
    void log(level lvl, std::format_string<Args...> fmt, Args&&... args)
    {
        logger<Tag>::log(lvl, fmt, std::forward<Args>(args)...);
    }

    // A runtime handle onto this TU's logger (its own logger<Tag>, or the global one),
    // to pass down into code that cannot know this TU's NIO_LOG_TAG at its own compile
    // time (e.g. a shared library serving multiple differently-tagged callers).
    template <ce_string Tag = ::nio::core::log::current_tag>
    logger_ref ref() noexcept
    {
        return logger<Tag>::ref();
    }

#ifdef __unix__
    // syslog sink for this TU's own tag - use instead of respelling NIO_LOG_TAG as
    // sink::syslog<"..."> literal. static: see current_tag above for why.
    static constexpr direct_sink_fn syslog_sink = sink::syslog<current_tag>;
#endif
}

}

#define NIO_SHOULD_LOG(LEVEL) \
    (::nio::core::log::ct_should_log<::nio::core::log::level::LEVEL>() && ::nio::core::log::current::rt_should_log(::nio::core::log::level::LEVEL))

#ifndef NIO_LOG_WITH_SOURCE
#define NIO_LOG(LEVEL, FMT, ...)                                                                            \
    do {                                                                                                    \
        if (NIO_SHOULD_LOG(LEVEL))                                                                          \
            ::nio::core::log::current::log(::nio::core::log::level::LEVEL, FMT __VA_OPT__(, ) __VA_ARGS__); \
    } while (0)
#else
#define NIO_LOG(LEVEL, FMT, ...)                                                                                                           \
    do {                                                                                                                                   \
        if (NIO_SHOULD_LOG(LEVEL))                                                                                                         \
            ::nio::core::log::current::log(::nio::core::log::level::LEVEL, "[{}:{}] " FMT, __FILE__, __LINE__ __VA_OPT__(, ) __VA_ARGS__); \
    } while (0)
#endif

#ifndef NIO_LOG_WITH_SOURCE
#define NIO_VLOG(LEVEL, FMT, ...)                                                  \
    do {                                                                           \
        if (::nio::core::log::current::rt_should_log(LEVEL))                       \
            ::nio::core::log::current::log(LEVEL, FMT __VA_OPT__(, ) __VA_ARGS__); \
    } while (0)
#else
#define NIO_VLOG(LEVEL, FMT, ...)                                                                                 \
    do {                                                                                                          \
        if (::nio::core::log::current::rt_should_log(LEVEL))                                                      \
            ::nio::core::log::current::log(LEVEL, "[{}:{}] " FMT, __FILE__, __LINE__ __VA_OPT__(, ) __VA_ARGS__); \
    } while (0)
#endif

#ifndef NIO_LOG_WITH_SOURCE
#define NIO_LOG_REF(LOGGER, LEVEL, FMT, ...)                                                                                             \
    do {                                                                                                                                 \
        if (::nio::core::log::ct_should_log<::nio::core::log::level::LEVEL>() && (LOGGER).rt_should_log(::nio::core::log::level::LEVEL)) \
            ::nio::core::log::log((LOGGER), ::nio::core::log::level::LEVEL, FMT __VA_OPT__(, ) __VA_ARGS__);                             \
    } while (0)
#else
#define NIO_LOG_REF(LOGGER, LEVEL, FMT, ...)                                                                                                \
    do {                                                                                                                                    \
        if (::nio::core::log::ct_should_log<::nio::core::log::level::LEVEL>() && (LOGGER).rt_should_log(::nio::core::log::level::LEVEL))    \
            ::nio::core::log::log((LOGGER), ::nio::core::log::level::LEVEL, "[{}:{}] " FMT, __FILE__, __LINE__ __VA_OPT__(, ) __VA_ARGS__); \
    } while (0)
#endif

// clang-format off
#define NIO_LOG_TRACE(FMT, ...) NIO_LOG(trace, FMT __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_DEBUG(FMT, ...) NIO_LOG(debug, FMT __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_INFO(FMT, ...)  NIO_LOG(info, FMT __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_WARN(FMT, ...)  NIO_LOG(warn, FMT __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_ERROR(FMT, ...) NIO_LOG(error, FMT __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_FATAL(FMT, ...) NIO_LOG(fatal, FMT __VA_OPT__(, ) __VA_ARGS__)

#define NIO_LOG_TRACE_REF(LOGGER, FMT, ...) NIO_LOG_REF(LOGGER, trace, FMT __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_DEBUG_REF(LOGGER, FMT, ...) NIO_LOG_REF(LOGGER, debug, FMT __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_INFO_REF(LOGGER, FMT, ...)  NIO_LOG_REF(LOGGER, info, FMT __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_WARN_REF(LOGGER, FMT, ...)  NIO_LOG_REF(LOGGER, warn, FMT __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_ERROR_REF(LOGGER, FMT, ...) NIO_LOG_REF(LOGGER, error, FMT __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_FATAL_REF(LOGGER, FMT, ...) NIO_LOG_REF(LOGGER, fatal, FMT __VA_OPT__(, ) __VA_ARGS__)
// clang-format on
