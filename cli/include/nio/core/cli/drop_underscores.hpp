#pragma once

#include <algorithm>
#include <string_view>

#include <clinok/cli.hpp>

namespace nio::core::cli::details
{

template <auto>
void f();

template <typename O>
concept has_underscore_name = requires {
    {
        O::name()
    } -> std::same_as<std::string_view>;

    requires O::name().contains('_');
};

template <typename O>
consteval auto drop_underscore_in_array()
{
    std::array<char, O::name().size()> ret;
    for (size_t i = 0; i < O::name().size(); i++) {
        ret[i] = O::name()[i];
    }
    std::replace(ret.begin(), ret.end(), '_', '-');
    return ret;
}

template <typename O>
constexpr auto dropped_underscore_array = drop_underscore_in_array<O>();

template <typename O>
constexpr std::string_view dropped_underscore = std::string_view { dropped_underscore_array<O>.data(), dropped_underscore_array<O>.size() };

}

namespace clinok
{

// '_' of a field name becomes '-' in its option, as options are usually spelled
template <::nio::core::cli::details::has_underscore_name O>
inline constexpr std::string_view name_of<O> = std::string_view { ::nio::core::cli::details::dropped_underscore<O> };

}
