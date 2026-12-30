#pragma once

#include <memory>
#include <utility>

#include "nio/core/invariant.hpp"

namespace nio::core
{

// Copies share one `F`, whose operator() is called as const
template <typename F>
struct shared_function
{
    shared_function(F f)
        : ptr_(std::make_shared<F>(std::move(f)))
    {
    }

    shared_function(const shared_function &) = default;
    shared_function &operator=(const shared_function &) = default;

    shared_function(shared_function &&) = default;
    shared_function &operator=(shared_function &&) = default;

    explicit operator bool() const noexcept
    {
        return ptr_;
    }

    template <typename... Args>
    decltype(auto) operator()(Args &&...args) const
    {
        NIO_INVARIANT(ptr_);
        return std::as_const(*ptr_)(std::forward<Args>(args)...);
    }

private:
    std::shared_ptr<F> ptr_;
};

} // namespace nio::core
