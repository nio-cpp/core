#pragma once

#include <coroutine>
#include <cstddef>
#include <functional>
#include <utility>

#include <nio/core/invariant.hpp>

namespace nio::core
{

// clang-format off
struct add_ref_t {};
struct dont_add_ref_t {};
inline constexpr add_ref_t add_ref{};
inline constexpr dont_add_ref_t dont_add_ref{};
// clang-format on

// NOTE: T needs intrusive_ptr_add_ref(T*) and intrusive_ptr_release(T*) found by ADL; the last release destroys it
template <typename T>
struct intrusive_ptr
{
    using element_type = T;

    intrusive_ptr() = default;
    intrusive_ptr(std::nullptr_t) noexcept {}

    explicit intrusive_ptr(add_ref_t, T* ptr)
        : ptr_(ptr)
    {
        if (ptr_ != nullptr) {
            intrusive_ptr_add_ref(ptr_);
        }
    }

    explicit intrusive_ptr(dont_add_ref_t, T* ptr)
        : ptr_(ptr)
    {
    }

    intrusive_ptr(const intrusive_ptr<T>& rhs)
        : ptr_(rhs.ptr_)
    {
        if (ptr_ != nullptr) {
            intrusive_ptr_add_ref(ptr_);
        }
    }

    intrusive_ptr(intrusive_ptr<T>&& rhs) noexcept
        : ptr_(std::exchange(rhs.ptr_, nullptr))
    {
    }

    intrusive_ptr& operator=(const intrusive_ptr<T>& rhs)
    {
        intrusive_ptr<T> tmp(rhs);
        swap(*this, tmp);
        return *this;
    }

    intrusive_ptr& operator=(intrusive_ptr<T>&& rhs) noexcept
    {
        intrusive_ptr<T> tmp(std::move(rhs));
        swap(*this, tmp);
        return *this;
    }

    friend void swap(intrusive_ptr<T>& lhs, intrusive_ptr<T>& rhs) noexcept
    {
        std::swap(lhs.ptr_, rhs.ptr_);
    }

    explicit operator bool() const noexcept
    {
        return ptr_;
    }

    T* get() const noexcept
    {
        return ptr_;
    }

    T* detach() noexcept
    {
        return std::exchange(ptr_, nullptr);
    }

    void reset()
    {
        T* tmp = std::exchange(ptr_, nullptr);
        if (tmp) {
            intrusive_ptr_release(tmp);
        }
    }

    T& operator*() const noexcept
    {
        NIO_INVARIANT(ptr_ != 0);
        return *ptr_;
    }

    T* operator->() const noexcept
    {
        NIO_INVARIANT(ptr_ != 0);
        return ptr_;
    }

    ~intrusive_ptr()
    {
        reset();
    }

private:
    T* ptr_ = nullptr;
};

template <typename T, typename... Args>
core::intrusive_ptr<T> make_intrusive(add_ref_t, Args&&... args)
{
    return core::intrusive_ptr<T>(add_ref, new T(std::forward<Args>(args)...));
}

template <typename T, typename... Args>
core::intrusive_ptr<T> make_intrusive(dont_add_ref_t, Args&&... args)
{
    return core::intrusive_ptr<T>(dont_add_ref, new T(std::forward<Args>(args)...));
}

/*
Breaks a recursion in operator== of std::expected<intrusive_ptr<T>, E> on MSVC STL and libc++, which `handle == nullptr`
of kelcoro hits; only a null handle comes here
*/
template <typename X, typename P>
constexpr bool operator==(const intrusive_ptr<X>& lhs, std::coroutine_handle<P> rhs) noexcept
{
    return !lhs && !rhs;
}

}

namespace std
{

template <typename T>
struct hash<nio::core::intrusive_ptr<T>>
{
    size_t operator()(const nio::core::intrusive_ptr<T>& ptr) const noexcept
    {
        return std::hash<T*> {}(ptr.get());
    }
};

}
