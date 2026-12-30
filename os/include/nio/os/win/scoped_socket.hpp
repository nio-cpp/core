#pragma once

#include <cstdint>
#include <utility>

namespace nio::os::win
{

struct [[nodiscard("Ignored scoped_socket: close will exec immediately, not at scope exit")]] scoped_socket
{
    static constexpr std::int64_t invalid_v = -1;

    scoped_socket() = default;

    explicit scoped_socket(std::int64_t handle) noexcept
        : handle_(handle)
    {
    }

    scoped_socket(const scoped_socket&) = delete;
    scoped_socket& operator=(const scoped_socket&) = delete;

    scoped_socket(scoped_socket&& other) noexcept
    {
        *this = std::move(other);
    }

    scoped_socket& operator=(scoped_socket&& other) noexcept
    {
        if (&other == this) {
            return *this;
        }
        reset();
        std::swap(handle_, other.handle_);
        return *this;
    }

    ~scoped_socket()
    {
        reset();
    }

    bool has_value() const noexcept
    {
        return handle_ != invalid_v;
    }

    explicit operator bool() const noexcept
    {
        return has_value();
    }

    std::int64_t* out() noexcept
    {
        return &handle_;
    }

    std::int64_t get() const noexcept
    {
        return handle_;
    }

    std::int64_t extract() noexcept
    {
        return std::exchange(handle_, invalid_v);
    }

    void reset() noexcept;

protected:
    std::int64_t handle_ = invalid_v;
};

}
