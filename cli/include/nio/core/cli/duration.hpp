#pragma once

#include <chrono>

#include <clinok/type_descriptor.hpp>

#include "nio/core/string/duration_utils.hpp"
#include "nio/core/unreachable.hpp"

namespace nio::core::cli::details
{

template <typename T>
inline clinok::args_t::iterator parse_duration(
    clinok::args_t::iterator b,
    clinok::args_t::iterator e,
    T& out, clinok::errc& ec)
{
    if (b == e) {
        ec = clinok::errc::argument_missing;
        return b;
    }

    auto r = b + 1;

    std::string_view str(*b);

    if (str.size() < 2) {
        ec = clinok::errc::invalid_argument;
        return r;
    }

    std::optional<T> res = nio::core::parse_duration<T>(str);
    if (!res) {
        ec = clinok::errc::invalid_argument;
        return r;
    }

    out = *res;

    return r;
}

}

namespace clinok
{

template <>
struct type_descriptor<std::chrono::nanoseconds>
{

    constexpr static std::string_view placeholder()
    {
        return "<int><ns/us/ms/s/m/h>";
    }

    static inline args_t::iterator parse_option(
        args_t::iterator b,
        args_t::iterator e,
        std::chrono::nanoseconds& out, errc& ec)
    {
        using namespace nio::core::cli;
        return details::parse_duration(b, e, out, ec);
    }

    static constexpr std::string_view possible_values_description()
    {
        return "[5ns, 1000us, 100ms, 59s, 5m, 1h]";
    }
};

template <>
struct type_descriptor<std::chrono::microseconds>
{

    constexpr static std::string_view placeholder()
    {
        return "<int><us/ms/s/m/h>";
    }

    static inline args_t::iterator parse_option(
        args_t::iterator b,
        args_t::iterator e,
        std::chrono::microseconds& out, errc& ec)
    {
        using namespace nio::core::cli;
        return details::parse_duration(b, e, out, ec);
    }

    constexpr static std::string_view possible_values_description()
    {
        return "[1000us, 100ms, 59s, 5m, 1h]";
    }
};

template <>
struct type_descriptor<std::chrono::milliseconds>
{

    constexpr static std::string_view placeholder()
    {
        return "<int><ms/s/m/h>";
    }

    static inline args_t::iterator parse_option(
        args_t::iterator b,
        args_t::iterator e,
        std::chrono::milliseconds& out, errc& ec)
    {
        using namespace nio::core::cli;
        return details::parse_duration(b, e, out, ec);
    }

    constexpr static std::string_view possible_values_description()
    {
        return "[100ms, 59s, 5m, 1h]";
    }
};

template <>
struct type_descriptor<std::chrono::seconds>
{

    constexpr static std::string_view placeholder()
    {
        return "<int><s/m/h>";
    }

    static inline args_t::iterator parse_option(
        args_t::iterator b,
        args_t::iterator e,
        std::chrono::seconds& out, errc& ec)
    {
        using namespace nio::core::cli;
        return details::parse_duration(b, e, out, ec);
    }

    constexpr static std::string_view possible_values_description()
    {
        return "[59s, 5m, 1h]";
    }
};

}
