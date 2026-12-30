#pragma once

#include <ctime>
#include <format>

#include <clinok/type_descriptor.hpp>

#include "nio/core/error.hpp"

namespace nio::core::cli
{

struct timestamp_logic
{
};

}

namespace clinok
{

template <>
struct type_descriptor<nio::core::cli::timestamp_logic>
{
    static constexpr int32_t unix_2025_11_01 = 1'762'017'245;
    static constexpr int32_t unix_2038_01_19 = INT32_MAX;

    constexpr static std::string_view placeholder()
    {
        return "<int>";
    }

    static std::string possible_values_description()
    {
        return std::format("[{}, {}]", unix_2025_11_01, unix_2038_01_19);
    }

    static inline args_t::iterator parse_option(
        args_t::iterator b,
        args_t::iterator e,
        time_t& out, errc& ec)
    {
        auto r = type_descriptor<time_t>::parse_option(b, e, out, ec);

        if (ec != errc::ok) {
            return r;
        }

        if (out == 0) {
            out = time(nullptr);
            if (out == (time_t) -1) {
                throw nio::core::error("time() failed");
            }

            return r;
        }

        if (out < unix_2025_11_01 || out > unix_2038_01_19) {
            ec = errc::invalid_argument;
            return r;
        }

        return r;
    }
};
}
