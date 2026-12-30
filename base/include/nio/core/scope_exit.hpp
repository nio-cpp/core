#pragma once

#if __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunknown-attributes"
#endif

#include <type_traits>
#include <utility>

#include <nio/core/log.hpp>

#if __cplusplus >= 202002L
#define LOGIC_GUARDS_CONSTEXPR_DCTOR constexpr
#else
#define LOGIC_GUARDS_CONSTEXPR_DCTOR
#endif

// NOTE: an `fn` that frees the memory of its own guard touches nothing of it after that, its captures included

namespace nio::core
{

template <typename Foo>
struct [[nodiscard(
    "Ignored scope_exit: cleanup will run immediately, not at scope exit")]]
scope_exit
{
    [[no_unique_address]] Foo fn;

    LOGIC_GUARDS_CONSTEXPR_DCTOR
    ~scope_exit() noexcept(noexcept(fn())) { (void) fn(); }
};
template <typename T>
scope_exit(T &&) -> scope_exit<std::decay_t<T>>;

// `fn` runs unless no_longer_needed() is called first
template <typename Foo>
struct [[nodiscard(
    "Ignored scope_failure: cleanup will run immediately, not at scope exit")]]
scope_failure
{
    [[no_unique_address]] Foo fn;
    bool failed = true;

    void operator=(scope_failure &&) = delete;

    LOGIC_GUARDS_CONSTEXPR_DCTOR
    ~scope_failure() noexcept(noexcept(fn()))
    {
        if (failed)
            (void) fn();
    }
    constexpr void no_longer_needed() noexcept { failed = false; }
    constexpr void use_and_forget() noexcept(noexcept(fn()))
    {
        failed = false;
        (void) fn();
    }
};
template <typename T>
scope_failure(T &&) -> scope_failure<std::decay_t<T>>;

} // namespace nio::core

namespace nio::core::details
{

struct maker
{
    template <typename T>
    constexpr auto operator+(T &&fn) const
        noexcept(std::is_nothrow_constructible_v<std::decay_t<T>, T &&>)
    {
        return scope_exit { std::forward<T>(fn) };
    }
    template <typename T>
    constexpr auto operator-(T &&fn) const
        noexcept(std::is_nothrow_constructible_v<std::decay_t<T>, T &&>)
    {
        return scope_failure { std::forward<T>(fn) };
    }
};

} // namespace nio::core::details

#define NIO_LOGIC_GUARDS_CONCAT_IMPL_EXPAND(a, b, c) a##_##b##_##c
#define NIO_LOGIC_GUARDS_CONCAT_IMPL(a, b, c) \
    NIO_LOGIC_GUARDS_CONCAT_IMPL_EXPAND(a, b, c)
#define NIO_LOGIC_GUARDS_CONCAT(a, b, c) \
    NIO_LOGIC_GUARDS_CONCAT_IMPL(a, b, c)

/*
    NIO_ON_SCOPE_EXIT
    {
        ::close(fd);
    };
    NIO_ON_SCOPE_FAILURE(rollback)
    {
        std::filesystem::remove(path);
    };
    write_file(path);
    rollback.no_longer_needed();
*/
#define NIO_ON_SCOPE_EXIT                                                     \
    [[maybe_unused]] const auto NIO_LOGIC_GUARDS_CONCAT(scope_exit, __LINE__, \
        __COUNTER__)                                                          \
        = ::nio::core::details::maker {} + [&]()
#define NIO_ON_SCOPE_FAILURE(NAME) \
    auto NAME = ::nio::core::details::maker {} - [&]()

#define NIO_LOG_ON_EXIT(LEVEL, MSG, ...)                \
    NIO_ON_SCOPE_EXIT                                   \
    {                                                   \
        NIO_LOG(LEVEL, MSG __VA_OPT__(, ) __VA_ARGS__); \
    }

#define NIO_LOG_TRACE_ON_EXIT(MSG, ...) \
    NIO_LOG_ON_EXIT(trace, MSG __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_DEBUG_ON_EXIT(MSG, ...) \
    NIO_LOG_ON_EXIT(debug, MSG __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_INFO_ON_EXIT(MSG, ...) \
    NIO_LOG_ON_EXIT(info, MSG __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_WARN_ON_EXIT(MSG, ...) \
    NIO_LOG_ON_EXIT(warn, MSG __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_ERROR_ON_EXIT(MSG, ...) \
    NIO_LOG_ON_EXIT(error, MSG __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_FATAL_ON_EXIT(MSG, ...) \
    NIO_LOG_ON_EXIT(fatal, MSG __VA_OPT__(, ) __VA_ARGS__)

#define NIO_LOG_ON_FAILURE(NAME, LEVEL, MSG, ...)       \
    NIO_ON_SCOPE_FAILURE(NAME)                          \
    {                                                   \
        NIO_LOG(LEVEL, MSG __VA_OPT__(, ) __VA_ARGS__); \
    }

#define NIO_LOG_TRACE_ON_FAILURE(NAME, MSG, ...) \
    NIO_LOG_ON_FAILURE(NAME, trace, MSG __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_DEBUG_ON_FAILURE(NAME, MSG, ...) \
    NIO_LOG_ON_FAILURE(NAME, debug, MSG __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_INFO_ON_FAILURE(NAME, MSG, ...) \
    NIO_LOG_ON_FAILURE(NAME, info, MSG __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_WARN_ON_FAILURE(NAME, MSG, ...) \
    NIO_LOG_ON_FAILURE(NAME, warn, MSG __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_ERROR_ON_FAILURE(NAME, MSG, ...) \
    NIO_LOG_ON_FAILURE(NAME, error, MSG __VA_OPT__(, ) __VA_ARGS__)
#define NIO_LOG_FATAL_ON_FAILURE(NAME, MSG, ...) \
    NIO_LOG_ON_FAILURE(NAME, fatal, MSG __VA_OPT__(, ) __VA_ARGS__)

#if __clang__
#pragma clang diagnostic pop
#endif
