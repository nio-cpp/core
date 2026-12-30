#pragma once

#include <concepts>
#include <optional>
#include <string_view>

namespace nio::core
{

template <typename T>
struct enum_parser
{
    // static std::optional<T> parse(std::string_view str)
};

template <typename D>
concept enum_parsable = requires(std::string_view s) {
    { enum_parser<D>::parse(s) } -> std::same_as<std::optional<D>>;
};

}
