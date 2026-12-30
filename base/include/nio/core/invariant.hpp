#pragma once

#include <nio/core/error.hpp>
#include <nio/core/log.hpp>

#define NIO_LOG_AND_THROW(MSG, ...)                                    \
    do {                                                               \
        std::string msg = std::format(MSG __VA_OPT__(, ) __VA_ARGS__); \
        NIO_LOG_ERROR("{}", msg);                                      \
        throw ::nio::core::error(msg);                                 \
    } while (0)

#define NIO_FATAL_ERROR(MSG, ...)                      \
    do {                                               \
        NIO_LOG_FATAL(MSG __VA_OPT__(, ) __VA_ARGS__); \
        std::terminate();                              \
    } while (0)

#define NIO_INVARIANT(...)                                                                       \
    do {                                                                                         \
        if (!(__VA_ARGS__))                                                                      \
            NIO_FATAL_ERROR("Failed invariant `{}` in {}:{}", #__VA_ARGS__, __FILE__, __LINE__); \
    } while (0)

#define NIO_INVARIANT_MSG(MSG, ...)                                                                       \
    do {                                                                                                  \
        if (!(__VA_ARGS__))                                                                               \
            NIO_FATAL_ERROR("{}. Failed invariant `{}` in {}:{}", MSG, #__VA_ARGS__, __FILE__, __LINE__); \
    } while (0)
