#pragma once

#include <pfr/core.hpp>
#include <pfr/core_name.hpp>

#include "nio/core/meta/constexpr_string.hpp"
#include "nio/core/meta/field_info.hpp"
#include "nio/core/meta/visit_index.hpp"
#include "nio/core/string/string_switch.hpp"

namespace nio::core
{

#define FWD(X) std::forward<decltype(X)>(X)

// A variable, because pfr::get_name<I, T>() called inline in templates (string_switch) compiles to strlen() at run time
template <size_t I, typename T>
constexpr std::string_view field_name_v = pfr::get_name<I, T>();

template <size_t I, typename T>
using field_info_t = field_info<I, ce_string<field_name_v<I, T>.size()> { field_name_v<I, T> }>;

namespace details
{
    template <ce_string Name, typename T>
    constexpr size_t field_index()
    {
        constexpr auto names = pfr::names_as_array<T>();
        size_t index = 0;
        for (std::string_view name : names) {
            if (name == Name.as_string_view()) {
                return index;
            }
            index++;
        }
        return -1;
    }

    template <size_t... I>
    constexpr void visit_object_helper(auto&& t, auto&& functor, std::integer_sequence<size_t, I...>)
    {
        using T = std::remove_cvref_t<decltype(t)>;
        auto one_field = [&]<size_t J>(std::index_sequence<J>) {
            using Info = field_info_t<J, T>;
            functor.template operator()<Info>(pfr::get<J>(FWD(t)));
        };
        (one_field(std::index_sequence<I> {}), ...);
    }

    template <typename T, size_t... I>
    constexpr void visit_struct_helper(auto&& functor, std::integer_sequence<size_t, I...>)
    {
        auto one_field = [&]<size_t J>(std::index_sequence<J>) {
            using Info = field_info_t<J, T>;
            functor.template operator()<Info>();
        };
        (one_field(std::index_sequence<I> {}), ...);
    }

} // namespace nio::core::details

// size_t(-1) if `T` has no field `Name`
template <ce_string Name, typename T>
constexpr size_t field_index_v = details::field_index<Name, T>();

template <ce_string Name, typename T>
constexpr bool has_field_v = field_index_v<Name, T> < pfr::tuple_size_v<T>;

/*
`Info` is a core::field_info; a `Size` visits only the first `Size` fields

    core::visit_object(obj, []<typename Info>(auto&& value) {
        std::println("{} = {}", Info::name, value);
    });
*/
template <size_t Size = size_t(-1)>
constexpr void visit_object(auto&& t, auto&& functor)
{
    using T = std::remove_cvref_t<decltype(t)>;
    constexpr auto N = Size != size_t(-1) ? Size : pfr::tuple_size_v<T>;

    auto seq = std::make_index_sequence<N> {};
    details::visit_object_helper(FWD(t), FWD(functor), seq);
}

// As visit_object() with `functor.template operator()<Info>()`, without an object
template <typename T, size_t Size = size_t(-1)>
constexpr void visit_struct(auto&& functor)
{
    using U = std::remove_cvref_t<T>;
    constexpr auto N = Size != size_t(-1) ? Size : pfr::tuple_size_v<U>;

    auto seq = std::make_index_sequence<N> {};

    details::visit_struct_helper<U>(FWD(functor), seq);
}

// `known.template operator()<Info>()` for the field named `field_name`, `unknown()` if there is none
template <typename T, size_t Size = size_t(-1)>
constexpr void visit_struct_field(std::string_view field_name, auto&& known, auto&& unknown)
{
    using U = std::remove_cvref_t<T>;
    constexpr auto N = Size != size_t(-1) ? Size : pfr::tuple_size_v<U>;
    auto seq = std::make_index_sequence<N> {};

    constexpr size_t kUnknown = size_t(-1);

    auto proxy_known = [&]<std::size_t I>() {
        known.template operator()<field_info_t<I, T>>();
    };

    size_t index = [&]<size_t... I>(std::index_sequence<I...>) {
        string_switch<size_t> s(field_name);
        return (s | ... | string_switch<size_t>::case_t(field_name_v<I, U>, I)).or_default(kUnknown);
    }(seq);
    if (index != kUnknown) [[likely]] {
        return visit_index<N - 1>(proxy_known, index);
    }
    return unknown();
}

// As visit_struct_field() with the field: `known.template operator()<Info>(field)`
template <size_t Size = size_t(-1)>
constexpr void visit_object_field(auto&& t, std::string_view field_name, auto&& known, auto&& unknown)
{
    using T = std::remove_cvref_t<decltype(t)>;

    auto proxy_known = [&]<typename Info>() {
        known.template operator()<Info>(pfr::get<Info::index>(FWD(t)));
    };
    visit_struct_field<T, Size>(field_name, proxy_known, unknown);
}

#undef FWD
} // nio::core
