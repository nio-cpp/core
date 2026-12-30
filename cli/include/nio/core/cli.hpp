#pragma once

#include "nio/core/cli/drop_underscores.hpp"
#include "nio/core/cli/duration.hpp"
#include "nio/core/cli/log.hpp"
#include "nio/core/cli/ranged_int.hpp"
#include "nio/core/cli/timestamp.hpp"

#define DURATION_NS(...) OPTION(std::chrono::nanoseconds, __VA_ARGS__)
#define DURATION_US(...) OPTION(std::chrono::microseconds, __VA_ARGS__)
#define DURATION_MS(...) OPTION(std::chrono::milliseconds, __VA_ARGS__)
#define DURATION_S(NAME, ...) OPTION(std::chrono::seconds, NAME, __VA_ARGS__)
#define LOG_LEVEL(NAME, ...) OPTION(nio::core::log::level, NAME, __VA_ARGS__)
#define LOG_OUT(NAME, ...) OPTION(nio::core::log::direct_sink_fn, NAME, __VA_ARGS__)

#define RANGED_INT(NAME, MIN, MAX, ...) \
    INTEGER(NAME, __VA_ARGS__)          \
    SET_LOGIC_TYPE(NAME, nio::core::cli::ranged_int<MIN, MAX>)

#define U_INTEGER(...) OPTION(::std::size_t, __VA_ARGS__)
#define STR(...) OPTION(::std::string, __VA_ARGS__)
#define TIMESTAMP(NAME, ...)            \
    OPTION(::time_t, NAME, __VA_ARGS__) \
    SET_LOGIC_TYPE(NAME, ::nio::core::cli::timestamp_logic)
