#pragma once

#include <ranges>
#include <unordered_map>

#include <nio/core/log/serialize.hpp>
#include <nio/core/string/formatters.hpp>

#include <clinok/type_descriptor.hpp>

#include "nio/core/string/string_switch.hpp"

namespace clinok
{

namespace details
{
    template <typename T>
    args_t::iterator parse_from_map(const std::unordered_map<std::string_view, T>& map, args_t::iterator b, args_t::iterator e, T& out, errc& ec)
    {
        if (b == e) {
            ec = errc::argument_missing;
            return b;
        }
        auto r = b + 1;

        auto it = map.find(std::string_view { *b });
        if (it != map.end()) {
            out = it->second;
        } else {
            ec = errc::invalid_argument;
        }

        return r;
    }

    template <typename T>
    std::string describe_map(const std::unordered_map<std::string_view, T>& map)
    {
        return std::format("[{}]", map | std::views::keys);
    }
}

template <>
struct type_descriptor<nio::core::log::level>
{
    constexpr static std::string_view placeholder()
    {
        return "<string>";
    }

    static args_t::iterator parse_option(args_t::iterator b, args_t::iterator e, nio::core::log::level& out, errc& ec)
    {
        return details::parse_from_map(nio::core::log::map_level, b, e, out, ec);
    }

    static std::string possible_values_description()
    {
        return details::describe_map(nio::core::log::map_level);
    }
};

template <>
struct type_descriptor<nio::core::log::direct_sink_fn>
{
    constexpr static std::string_view placeholder()
    {
        return "<string>";
    }

    static args_t::iterator parse_option(args_t::iterator b, args_t::iterator e, nio::core::log::direct_sink_fn& out, errc& ec)
    {
        return details::parse_from_map(nio::core::log::map_sink, b, e, out, ec);
    }

    static std::string possible_values_description()
    {
        return details::describe_map(nio::core::log::map_sink);
    }
};

}
