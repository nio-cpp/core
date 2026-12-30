#pragma once

#include <compare>
#include <cstddef>
#include <format>
#include <functional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

#include "nio/core/invariant.hpp"

namespace nio::core
{

template <class CharT, class Traits = std::char_traits<CharT>>
class basic_zstring_view
{
public:
    using traits_type = Traits;
    using value_type = CharT;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using reference = value_type&;
    using const_reference = const value_type&;
    using const_iterator = typename std::basic_string_view<CharT, Traits>::const_iterator;
    using iterator = const_iterator;
    using const_reverse_iterator = typename std::basic_string_view<CharT, Traits>::const_reverse_iterator;
    using reverse_iterator = const_reverse_iterator;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;

    static constexpr size_type npos = std::basic_string_view<CharT, Traits>::npos;

    constexpr basic_zstring_view() noexcept = default;

    basic_zstring_view(const basic_zstring_view&) noexcept = default;
    basic_zstring_view& operator=(const basic_zstring_view&) noexcept = default;

    constexpr basic_zstring_view(std::nullptr_t) = delete;

    constexpr basic_zstring_view(const_pointer str) noexcept
    {
        NIO_INVARIANT(str != nullptr);
        view_ = view_type(str);
    }

    constexpr basic_zstring_view(const_pointer str, size_type len) noexcept
    {
        NIO_INVARIANT(str != nullptr);
        NIO_INVARIANT(str[len] == value_type {});
        view_ = view_type(str, len);
    }

    template <class Allocator>
    constexpr basic_zstring_view(const std::basic_string<CharT, Traits, Allocator>& str) noexcept
        : view_(str.data(), str.size())
    {
    }

    constexpr const_iterator begin() const noexcept
    {
        return view_.begin();
    }

    constexpr const_iterator cbegin() const noexcept
    {
        return view_.cbegin();
    }

    constexpr const_iterator end() const noexcept
    {
        return view_.end();
    }

    constexpr const_iterator cend() const noexcept
    {
        return view_.cend();
    }

    constexpr const_reverse_iterator rbegin() const noexcept
    {
        return view_.rbegin();
    }

    constexpr const_reverse_iterator crbegin() const noexcept
    {
        return view_.crbegin();
    }

    constexpr const_reverse_iterator rend() const noexcept
    {
        return view_.rend();
    }

    constexpr const_reverse_iterator crend() const noexcept
    {
        return view_.crend();
    }

    constexpr const_reference operator[](size_type pos) const noexcept
    {
        return view_[pos];
    }

    constexpr const_reference at(size_type pos) const
    {
        return view_.at(pos);
    }

    constexpr const_reference front() const noexcept
    {
        return view_.front();
    }

    constexpr const_reference back() const noexcept
    {
        return view_.back();
    }

    constexpr const_pointer data() const noexcept
    {
        return view_.data();
    }

    constexpr const_pointer c_str() const noexcept
    {
        return view_.data();
    }

    constexpr size_type size() const noexcept
    {
        return view_.size();
    }

    constexpr size_type length() const noexcept
    {
        return view_.length();
    }

    constexpr size_type max_size() const noexcept
    {
        return view_.max_size();
    }

    [[nodiscard]] constexpr bool empty() const noexcept
    {
        return view_.empty();
    }

    constexpr void remove_prefix(size_type n) noexcept
    {
        NIO_INVARIANT(n <= size());
        view_.remove_prefix(n);
    }

    void remove_suffix(size_type) = delete;

    constexpr basic_zstring_view substr(size_type pos) const
    {
        if (pos > size()) {
            throw std::out_of_range("basic_zstring_view::substr");
        }
        return basic_zstring_view(data() + pos, size() - pos);
    }

    constexpr std::basic_string_view<CharT, Traits> substr(size_type pos, size_type count) const
    {
        return view_.substr(pos, count);
    }

    constexpr int compare(std::basic_string_view<CharT, Traits> other) const noexcept
    {
        return view_.compare(other);
    }

    constexpr bool starts_with(std::basic_string_view<CharT, Traits> prefix) const noexcept
    {
        return view_.starts_with(prefix);
    }

    constexpr bool starts_with(value_type ch) const noexcept
    {
        return view_.starts_with(ch);
    }

    constexpr bool starts_with(const_pointer prefix) const noexcept
    {
        return view_.starts_with(prefix);
    }

    constexpr bool ends_with(std::basic_string_view<CharT, Traits> suffix) const noexcept
    {
        return view_.ends_with(suffix);
    }

    constexpr bool ends_with(value_type ch) const noexcept
    {
        return view_.ends_with(ch);
    }

    constexpr bool ends_with(const_pointer suffix) const noexcept
    {
        return view_.ends_with(suffix);
    }

    constexpr size_type find(std::basic_string_view<CharT, Traits> str, size_type pos = 0) const noexcept
    {
        return view_.find(str, pos);
    }

    constexpr size_type find(value_type ch, size_type pos = 0) const noexcept
    {
        return view_.find(ch, pos);
    }

    constexpr size_type find(const_pointer str, size_type pos, size_type count) const
    {
        return view_.find(str, pos, count);
    }

    constexpr size_type find(const_pointer str, size_type pos = 0) const
    {
        return view_.find(str, pos);
    }

    constexpr operator std::basic_string_view<CharT, Traits>() const noexcept
    {
        return view_;
    }

    constexpr std::basic_string_view<CharT, Traits> as_string_view() const noexcept
    {
        return view_;
    }

private:
    using view_type = std::basic_string_view<CharT, Traits>;

    inline static constexpr value_type empty_string_[1] = { value_type {} };

    view_type view_ { empty_string_, 0 };
};

template <class CharT, class Traits>
constexpr bool operator==(basic_zstring_view<CharT, Traits> lhs, basic_zstring_view<CharT, Traits> rhs) noexcept
{
    return lhs.as_string_view() == rhs.as_string_view();
}

template <class CharT, class Traits>
constexpr auto operator<=>(basic_zstring_view<CharT, Traits> lhs, basic_zstring_view<CharT, Traits> rhs) noexcept
{
    return lhs.as_string_view() <=> rhs.as_string_view();
}

template <class CharT, class Traits>
constexpr bool operator==(basic_zstring_view<CharT, Traits> lhs,
    std::type_identity_t<std::basic_string_view<CharT, Traits>> rhs) noexcept
{
    return lhs.as_string_view() == rhs;
}

template <class CharT, class Traits>
constexpr auto operator<=>(basic_zstring_view<CharT, Traits> lhs,
    std::type_identity_t<std::basic_string_view<CharT, Traits>> rhs) noexcept
{
    return lhs.as_string_view() <=> rhs;
}

template <class CharT, class Traits>
std::basic_ostream<CharT, Traits>& operator<<(std::basic_ostream<CharT, Traits>& os,
    basic_zstring_view<CharT, Traits> str)
{
    return os << str.as_string_view();
}

using zstring_view = basic_zstring_view<char>;

} // namespace nio::core

template <class CharT, class Traits>
struct std::formatter<nio::core::basic_zstring_view<CharT, Traits>, CharT>
    : std::formatter<std::basic_string_view<CharT, Traits>, CharT>
{
    auto format(nio::core::basic_zstring_view<CharT, Traits> str, auto& ctx) const -> decltype(ctx.out())
    {
        return std::formatter<std::basic_string_view<CharT, Traits>, CharT>::format(str.as_string_view(), ctx);
    }
};

template <class CharT, class Traits>
struct std::hash<nio::core::basic_zstring_view<CharT, Traits>>
    : std::hash<std::basic_string_view<CharT, Traits>>
{
};
