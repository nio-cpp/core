#pragma once

#include <cstddef>
#include <utility>

#include <nio/core/memory/intrusive_ptr.hpp>
#include <nio/core/memory/intrusive_ref_counter.hpp>
#include <nio/os/win/scoped_handle.hpp>

namespace nio::os::win
{

// A kernel handle shared by its owner and the operations in flight on it, as shared_socket for a SOCKET
struct shared_handle_impl : core::intrusive_ref_counter<shared_handle_impl>
{
    scoped_handle handle;

    shared_handle_impl() = default;

    explicit shared_handle_impl(scoped_handle h)
        : handle(std::move(h))
    {
    }

    bool has_value() const noexcept
    {
        return handle.has_value();
    }

    void* get() const noexcept
    {
        return handle.get();
    }

    void reset() noexcept
    {
        handle.reset();
    }
};

using shared_handle = nio::core::intrusive_ptr<shared_handle_impl>;

inline shared_handle make_shared_handle(scoped_handle h)
{
    return core::make_intrusive<shared_handle_impl>(core::add_ref, std::move(h));
}

}
