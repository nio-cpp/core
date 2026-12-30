#pragma once

#include <coroutine>
#include <type_traits>
#include <utility>
#include <variant>

namespace nio::core
{

/*
 * Helper to combine multiple function objects into a single overload set.
 *
 * Commonly used for `std::visit`:
 *   std::visit(matcher{
 *       [](int) { ... },
 *       [](std::string_view) { ... },
 *   }, variant);
 *
 * Usage:
 *   matcher<Foo, Bar> m;
 *   m(some_value); // Calls the matching `operator()` from Foo or Bar
 */
template <typename... Foos>
struct matcher : Foos...
{
    /* TODO: Remove after updating the macOS compiler/profile */
    constexpr explicit matcher(Foos... foos) noexcept((std::is_nothrow_move_constructible_v<Foos> && ...))
        : Foos(std::move(foos))...
    {
    }

    using Foos::operator()...;
};

template <typename... Foos>
matcher(Foos...) -> matcher<Foos...>;

// Like 'matcher', but forces all branches to return the same type (`Ret`).
// Useful when return types differ but should be unified (e.g. `const char*` vs `std::string`).
//
// Example:
// std::visit(matcher_r<std::string>(
//     [](int i) { return std::to_string(i); },
//     [](std::monostate) { return ""; }  // const char* — not the same type!
// ), v);
//
// Without matcher_r, you'd get a compile error due to inconsistent return types.
template <typename Ret, typename... Foos>
constexpr auto matcher_r(Foos&&... foos) noexcept(
    (... && std::is_nothrow_constructible_v<std::remove_cvref_t<Foos>, Foos&&>) )
{
    return [m = matcher { std::forward<Foos>(foos)... }](auto&&... args) -> Ret {
        // returns the result by RVO; no std::invoke for faster compilation and shorter errors
        return static_cast<Ret>(m(std::forward<decltype(args)>(args)...));
    };
}

// Shorthand for std::visit with matcher.
//
// Example:
// visit(v,
//     [](int) { ... },
//     [](std::string_view) { ... }
// );
template <typename V, typename... F>
decltype(auto) visit(V&& v, F&&... f)
{
    return std::visit(matcher(std::forward<F>(f)...), std::forward<V>(v));
}

// Same as visit, but forces return type to R (via matcher_r).
// Useful when lambdas return mixed types (e.g. "" vs std::string).
//
// Example:
// visit_r<std::string>(v,
//     [](int i) { return std::to_string(i); },
//     [](std::monostate) { return ""; }
// );
template <typename R, typename V, typename... F>
R visit_r(V&& v, F&&... f)
{
    return std::visit(matcher_r<R>(std::forward<F>(f)...), std::forward<V>(v));
}

// Same as visit, but handlers are coroutines (they return the same lazy task type).
// `visit` is not safe for them: the task of a handler runs after the temporary matcher is gone and
// it refers to the lambda. Here the matcher and the value live in the frame of this coroutine.
//
// Example:
// co_await visit_task(variant,
//     [&](const A& a) -> io::task<void> { co_await send(a); },
//     [&](const B& b) -> io::task<void> { co_await send(b); }
// );
template <typename V, typename... F>
auto visit_task(V v, F... f) -> decltype(std::visit(std::declval<matcher<F...>&>(), v))
{
    matcher<F...> m { std::move(f)... };
    co_return co_await std::visit(m, v);
}

} // nio::core
