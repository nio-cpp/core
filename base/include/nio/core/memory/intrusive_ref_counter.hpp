#pragma once

#include <cstddef>

#include "nio/core/memory/intrusive_ptr.hpp"

namespace nio::core
{

template <typename Derived>
struct intrusive_ref_counter
{
    intrusive_ref_counter() = default;
    intrusive_ref_counter(intrusive_ref_counter&&) = delete;
    intrusive_ref_counter& operator=(intrusive_ref_counter&&) = delete;

    friend void intrusive_ptr_add_ref(Derived* ptr) noexcept
    {
        ++counter(ptr).refs_;
    }

    friend void intrusive_ptr_release(Derived* ptr) noexcept
    {
        if (--counter(ptr).refs_ == 0) {
            delete ptr;
        }
    }

    core::intrusive_ptr<Derived> intrusive_from_this() noexcept
    {
        return core::intrusive_ptr<Derived>(core::add_ref, static_cast<Derived*>(this));
    }

    std::size_t use_count() const noexcept
    {
        return refs_;
    }

protected:
    ~intrusive_ref_counter() = default;

private:
    static intrusive_ref_counter& counter(Derived* ptr) noexcept
    {
        return *ptr;
    }

    std::size_t refs_ = 0;
};

/*
A handle keeps the object open, a self_ptr of its own tasks keeps only the memory, so the object is closed once the user
has dropped it, while its tasks are still running

    struct connection : core::intrusive_handle_counter<connection>
    {
        void on_last_handle() { start_close(); }
        io::task<void> read_loop(self_ptr self);
    };
*/
template <typename Derived>
struct intrusive_handle_counter
{
    using self_ptr = core::intrusive_ptr<intrusive_handle_counter>;

    intrusive_handle_counter()
    {
        static_assert(requires(Derived& d) { d.on_last_handle(); }, "Derived must provide on_last_handle()");
    }

    intrusive_handle_counter(intrusive_handle_counter&&) = delete;
    intrusive_handle_counter& operator=(intrusive_handle_counter&&) = delete;

    friend void intrusive_ptr_add_ref(Derived* ptr) noexcept
    {
        intrusive_handle_counter& c = *ptr;
        ++c.refs_;
        ++c.handles_;
    }

    // NOTE: on_last_handle() takes a self_ptr if it goes on after it returns
    friend void intrusive_ptr_release(Derived* ptr) noexcept
    {
        intrusive_handle_counter& c = *ptr;
        if (--c.handles_ == 0) {
            ptr->on_last_handle();
        }
        if (--c.refs_ == 0) {
            delete ptr;
        }
    }

    friend void intrusive_ptr_add_ref(intrusive_handle_counter* ptr) noexcept
    {
        ++ptr->refs_;
    }

    friend void intrusive_ptr_release(intrusive_handle_counter* ptr) noexcept
    {
        if (--ptr->refs_ == 0) {
            delete static_cast<Derived*>(ptr);
        }
    }

    self_ptr intrusive_from_this() noexcept
    {
        return self_ptr(core::add_ref, this);
    }

protected:
    ~intrusive_handle_counter() = default;

private:
    std::size_t refs_ = 0;
    std::size_t handles_ = 0;
};

}
