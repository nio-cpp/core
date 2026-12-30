#pragma once

#include <concepts>
#include <optional>
#include <string_view>
#include <variant>

#include "nio/core/error.hpp"
#include "nio/core/meta/name_type.hpp"
#include "nio/core/meta/traits.hpp"
#include "nio/core/meta/visit_index.hpp"
#include "nio/core/string/enum_parser.hpp"

namespace nio::core
{

/*
An aggregate whose `oneof_value` alternative is picked by the field named `discriminator` of the serialized object.
NOTE: the values of the enum type() returns are the indexes of the alternatives, and enum_parser parses it

    struct rule_t
    {
        std::variant<file_rule_t, url_rule_t> oneof_value;
        static constexpr std::string_view discriminator = "object_type";
        object_type_e type() const;
    };
*/
template <typename T>
concept oneof = core::aggregate<T> && requires(T t) {
    t.oneof_value;
    t.type();
    { T::discriminator } -> std::convertible_to<std::string_view>;
};

template <typename T>
using discriminator_t = decltype(std::declval<T>().type());

// visiter(the alternative emplaced), or error_handler(str) if `str` names none
template <enum_parsable D, typename... Ts>
void emplace_by_discriminator(std::string_view str, std::variant<Ts...>& out, auto&& visiter, auto&& error_handler)
{
    std::optional<D> parsed = enum_parser<D>::parse(str);
    if (!parsed) {
        error_handler(str);
        return;
    }

    std::size_t index = (std::size_t) parsed.value();
    if (index >= sizeof...(Ts)) {
        error_handler(str);
        return;
    }

    auto emplacer = [&]<std::size_t I>() {
        visiter(out.template emplace<I>());
    };
    core::visit_index<sizeof...(Ts) - 1>(emplacer, index);
}

// throws core::error if `str` names no alternative
template <enum_parsable D, typename... Ts>
void emplace_by_discriminator(std::string_view str, std::variant<Ts...>& out, auto&& visiter)
{
    emplace_by_discriminator<D>(str, out, visiter, [](std::string_view s) {
        throw core::error("Unexpected discriminant value `{}` for `{}`", s, core::name_of_type_v<D>);
    });
}

}
