#pragma once

#include <array>
#include <concepts>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <vector>

namespace nio::core
{

namespace details
{
    // std::equality_comparable_with<T, U> also needs equality_comparable<U> and common_reference_with<T, U>
    template <typename T, typename U>
    concept equal_cmp = requires(const T &t, const U &u) {
        { t == u } -> std::convertible_to<bool>;
    };

    template <typename T, typename R>
    concept equality_comparable_with_element = equal_cmp<std::ranges::range_value_t<R>, T>;

    // P2718 (GCC >= 15): a range-for keeps every temporary of its range expression alive, so a view of an owning
    // rvalue does not dangle there
#if defined(__cpp_range_based_for) && __cpp_range_based_for >= 202211L
    inline constexpr bool range_for_extends_temporaries = true;
#else
    inline constexpr bool range_for_extends_temporaries = false;
#endif
} // namespace details

/*
As std::views::split, with std::span chunks and a separator of any type `elem == sep` takes.
NOTE: borrowed only if Separator is trivially copyable
*/
template <
    std::ranges::contiguous_range R,
    details::equality_comparable_with_element<R> Separator>
    requires std::ranges::common_range<R>
struct span_split_view : std::ranges::view_interface<span_split_view<R, Separator>>
{
    using base_iterator = std::ranges::iterator_t<R>;

    base_iterator begin_ = {};
    base_iterator end_ = {};

    Separator sep_ {};

    static constexpr bool borrowed = std::is_trivially_copyable_v<Separator>;

    constexpr span_split_view() = default;

    constexpr span_split_view(R &r, Separator sep)
        : begin_(std::ranges::begin(r))
        , end_(std::ranges::end(r))
        , sep_(std::move(sep))
    {
    }

    // an rvalue R only if it is borrowed or P2718 keeps it alive
    constexpr span_split_view(R &&r, Separator sep)
        requires(!std::same_as<R &&, R &> && (std::ranges::borrowed_range<R> || details::range_for_extends_temporaries))
        : begin_(std::ranges::begin(r))
        , end_(std::ranges::end(r))
        , sep_(std::move(sep))
    {
    }

    struct iterator
    {
        using separator_t = std::conditional_t<borrowed, Separator, const Separator *>;

        base_iterator current {};
        base_iterator end {};
        separator_t sep {};

        // a real size of 0 at current == end is the trailing empty chunk, npos is the end
        static constexpr size_t unresolved = static_cast<size_t>(-1);
        static constexpr size_t npos = static_cast<size_t>(-2);

        mutable size_t cached_size_ = unresolved;

        using difference_type = std::ptrdiff_t;
        using value_type = decltype(std::span(current, std::size_t {}));
        using reference = value_type;
        // operator* returns a prvalue span, not a real reference, so legacy (Cpp17) algorithms
        // must see this as input_iterator_tag; iterator_concept drives the C++20 ranges side
        using iterator_concept = std::forward_iterator_tag;
        using iterator_category = std::input_iterator_tag;

        constexpr const Separator &sep_ref() const
        {
            if constexpr (borrowed) {
                return sep;
            } else {
                return *sep;
            }
        }

        constexpr size_t compute_size() const
        {
            if (cached_size_ == unresolved) {
                auto it = current;
                while (it != end && !(*it == sep_ref())) {
                    ++it;
                }
                cached_size_ = static_cast<size_t>(it - current);
            }
            return cached_size_;
        }

        constexpr auto operator*() const
        {
            // std::span(iterator, count) uses to_address, not *current -- safe even when
            // current == end (the trailing empty chunk), unlike &*current
            return std::span(current, compute_size());
        }

        constexpr iterator &operator++()
        {
            if (current == end) {
                // was the pending trailing-empty chunk; truly done now
                cached_size_ = npos;
                return *this;
            }
            current += compute_size();
            if (current != end) {
                ++current;
                cached_size_ = unresolved;
            } else {
                cached_size_ = npos; // reached end directly, no separator to pend on
            }
            return *this;
        }

        constexpr iterator operator++(int)
        {
            auto it = *this;
            ++*this;
            return it;
        }

        constexpr bool operator==(const iterator &o) const
        {
            return current == o.current && compute_size() == o.compute_size();
        }
    };

    constexpr iterator begin() const
    {
        // an already-empty source range has no chunks at all, not even one empty chunk
        if (begin_ == end_)
            return end();
        if constexpr (borrowed) {
            return { begin_, end_, sep_ };
        } else {
            return { begin_, end_, &sep_ };
        }
    }

    constexpr iterator end() const
    {
        if constexpr (borrowed) {
            return { end_, end_, sep_, iterator::npos };
        } else {
            return { end_, end_, &sep_, iterator::npos };
        }
    }
};

namespace views
{

    struct span_split_fn
    {
        template <typename Separator>
        struct adapter : std::ranges::range_adaptor_closure<adapter<Separator>>
        {
            constexpr adapter(Separator sep)
                : sep_(std::move(sep))
            {
            }

            template <typename R>
            constexpr auto operator()(R &&r) const
            {
                return span_split_view(std::forward<R>(r), sep_);
            }

            Separator sep_;
        };

        template <typename R, typename Separator>
        constexpr auto operator()(R &&r, Separator sep) const
        {
            return span_split_view(std::forward<R>(r), std::move(sep));
        }

        template <typename Separator>
        constexpr auto operator()(Separator sep) const
        {
            return adapter(std::move(sep));
        }
    };

    inline constexpr span_split_fn span_split;
} // namespace views

} // namespace nio::core

//-V::1061
namespace std::ranges
{

template <typename R, typename Separator>
constexpr bool enable_borrowed_range<nio::core::span_split_view<R, Separator>> = nio::core::span_split_view<R, Separator>::borrowed;

}
