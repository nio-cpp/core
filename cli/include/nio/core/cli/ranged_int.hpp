#pragma once

#include <cstdint>
#include <format>

#include <clinok/type_descriptor.hpp>

namespace nio::core::cli
{

template <std::int64_t Min, std::int64_t Max>
struct ranged_int
{
};

}

namespace clinok
{

template <std::int64_t Min, std::int64_t Max>
struct type_descriptor<nio::core::cli::ranged_int<Min, Max>>
{
    constexpr static std::string_view placeholder()
    {
        return "<int>";
    }

    static std::string possible_values_description()
    {
        return std::format("[{}...{}]", Min, Max);
    }

    static inline args_t::iterator parse_option(
        args_t::iterator b,
        args_t::iterator e,
        std::int64_t& out, errc& ec)
    {
        auto r = type_descriptor<int64_t>::parse_option(b, e, out, ec);

        if (ec != errc::ok) {
            return r;
        }

        if (Min > out || Max < out) {
            ec = errc::invalid_argument;
        }

        return r;
    }
};
}
