#pragma once

#include <cstdint>
#include <utility>

namespace nio::os::win
{

struct [[nodiscard("Ignored scoped_handle: close will exec immediately, not at scope exit")]] scoped_handle
{
    static constexpr std::uintptr_t invalid_v = -1;

    static void* invalid_handle()
    {
        return (void*) invalid_v;
    }

    scoped_handle() = default;

    explicit scoped_handle(void* handle) noexcept
        : handle_(handle)
    {
    }

    scoped_handle(const scoped_handle&) = delete;
    scoped_handle& operator=(const scoped_handle&) = delete;

    scoped_handle(scoped_handle&& other) noexcept
    {
        *this = std::move(other);
    }

    scoped_handle& operator=(scoped_handle&& other) noexcept
    {
        if (&other == this) {
            return *this;
        }
        reset();
        std::swap(handle_, other.handle_);
        return *this;
    }

    ~scoped_handle()
    {
        reset();
    }

    bool has_value() const noexcept
    {
        return handle_ != nullptr && handle_ != invalid_handle();
    }

    explicit operator bool() const noexcept
    {
        return has_value();
    }

    void* get() const noexcept
    {
        return handle_;
    }

    void* extract() noexcept
    {
        return std::exchange(handle_, invalid_handle());
    }

    void reset() noexcept;

protected:
    void* handle_ = invalid_handle();
};

}
