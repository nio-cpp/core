#pragma once

#include <concepts>
#include <functional>
#include <optional>
#include <utility>

namespace nio::core
{

// `std::optional` for a value that must be given, even if empty: a distinct type lets generic code tell it from an optional one
template <typename T>
struct required_optional : std::optional<T>
{
    using std::optional<T>::optional;
    using std::optional<T>::operator=;

    required_optional(const std::optional<T>& other)
        : std::optional<T>(other)
    {
    }

    required_optional(std::optional<T>&& other)
        : std::optional<T>(std::move(other))
    {
    }

    template <typename U>
        requires std::same_as<U, required_optional>
    friend bool operator==(const U& lhs, const U& rhs)
    {
        return static_cast<const std::optional<T>&>(lhs) == static_cast<const std::optional<T>&>(rhs);
    }
};

} // namespace nio::core

template <typename T>
struct std::hash<nio::core::required_optional<T>> : std::hash<std::optional<T>>
{
};
