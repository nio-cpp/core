#pragma once

#include <mutex>
#include <utility>

namespace nio::core
{

/*
A value reachable only under its mutex

    core::guarded<std::vector<int>> v;
    v.lock()->push_back(1);
    {
        auto locked = v.lock();
        locked->push_back(2);
        std::ranges::sort(*locked);
    }
*/
template <typename T>
struct guarded
{
    struct locked
    {
        T& operator*() const noexcept
        {
            return value_;
        }

        T* operator->() const noexcept
        {
            return &value_;
        }

    private:
        friend guarded;

        locked(std::mutex& mutex, T& value)
            : lock_(mutex)
            , value_(value)
        {
        }

        std::unique_lock<std::mutex> lock_;
        T& value_;
    };

    template <typename... Args>
    explicit guarded(Args&&... args)
        : value_(std::forward<Args>(args)...)
    {
    }

    guarded(guarded&&) = delete;
    guarded& operator=(guarded&&) = delete;

    locked lock()
    {
        return locked(mutex_, value_);
    }

private:
    std::mutex mutex_;
    T value_;
};

}
