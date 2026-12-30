#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>

#include <nio/core/memory/intrusive_ptr.hpp>
#include <nio/core/memory/intrusive_ref_counter.hpp>
#include <nio/os/win/scoped_socket.hpp>

namespace nio::os::win
{

struct shared_socket_impl : core::intrusive_ref_counter<shared_socket_impl>
{
    scoped_socket socket;

    shared_socket_impl() = default;

    explicit shared_socket_impl(scoped_socket sock)
        : socket(std::move(sock))
    {
    }

    bool has_value() const noexcept
    {
        return socket.has_value();
    }

    std::int64_t get() const noexcept
    {
        return socket.get();
    }

    void reset() noexcept
    {
        socket.reset();
    }
};

using shared_socket = nio::core::intrusive_ptr<shared_socket_impl>;

inline shared_socket make_shared_socket(scoped_socket sock)
{
    return core::make_intrusive<shared_socket_impl>(core::add_ref, std::move(sock));
}

}
