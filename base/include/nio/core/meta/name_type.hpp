#pragma once

#include <string_view>

namespace nio::core
{

namespace details
{

    template <typename T>
    constexpr std::string_view name_of_type()
    {
        std::string_view res = "";
#if defined(__GNUC__) && !defined(__clang__)
        res = __PRETTY_FUNCTION__;
        res.remove_prefix(
            sizeof("consteval std::string_view nio::core::details::name_of_type() [with T ="));
        auto idx = res.find(";");
        res.remove_suffix(res.size() - idx);
#elif defined(__clang__)
        res = __PRETTY_FUNCTION__;
        res.remove_prefix(sizeof("std::string_view nio::core::details::name_of_type() [T ="));
        res.remove_suffix(1);
#else
#error Unknown compiler
#endif
        return res;
    }

} // nio::core::details

// Spelled by the compiler, so for diagnostics only
template <typename T>
constexpr std::string_view name_of_type_v = details::name_of_type<T>();

} // nio::core
