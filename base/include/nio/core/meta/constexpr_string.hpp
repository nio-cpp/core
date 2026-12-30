#pragma once

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>

namespace nio::core
{

/*
A string template parameter of the length of the string: `template <ce_string Name>` deduces it from a literal.
A std::string_view or a pointer does not carry the length, so it is named: ce_string<name.size()> { name }
*/
template <size_t N>
struct ce_string
{
    constexpr ce_string() noexcept
        requires(N == 0)
    = default;

    constexpr ce_string(const char (&str)[N + 1]) noexcept
    {
        std::copy_n(str, N, data_.begin());
    }

    // Precondition: strlen(c_str) == N. A template, so that a literal takes the array constructor
    template <std::same_as<const char*> Pointer>
    constexpr ce_string(Pointer c_str)
        : ce_string(std::string_view { c_str })
    {
    }

    // Precondition: sv.size() == N
    constexpr ce_string(std::string_view sv)
    {
        if (sv.size() != N) {
            throw std::runtime_error("string_view size differs from ce_string size");
        }
        std::copy_n(sv.data(), N, data_.begin());
    }

    constexpr std::string_view as_string_view() const
    {
        return std::string_view { data_.data(), N };
    }

    constexpr std::string as_string() const
    {
        return std::string { data_.data(), N };
    }

    constexpr operator std::string_view() const
    {
        return as_string_view();
    }

    friend constexpr bool operator==(const ce_string& string, const char* rhs)
    {
        std::string_view right { rhs };
        return string.as_string_view() == right;
    }

    friend constexpr bool operator==(const char* lhs, const ce_string& string)
    {
        return string == lhs;
    }

    constexpr size_t size() const
    {
        return N;
    }

    constexpr bool empty() const
    {
        return N == 0;
    }

    constexpr const char* data() const
    {
        return data_.data();
    }

public:
    std::array<char, N + 1> data_ {}; // zero terminated
};

ce_string() -> ce_string<0>;

template <size_t Size>
ce_string(const char (&)[Size]) -> ce_string<Size - 1>;

template <size_t A, size_t B>
constexpr ce_string<A + B> operator+(const ce_string<A>& lhs, const ce_string<B>& rhs) noexcept
{
    char joined[A + B + 1] {};
    std::copy_n(lhs.data(), A, joined);
    std::copy_n(rhs.data(), B, joined + A);
    return joined;
}

} // namespace nio::core
