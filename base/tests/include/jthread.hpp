#pragma once

// std::jthread for the tests: the libc++ of Apple has none without -fexperimental-library
#include <thread>
#include <utility>

#ifdef __APPLE__
// TODO
struct jthread
{
    jthread() = default;

    template <typename F, typename... Args>
    explicit jthread(F&& f, Args&&... args)
        : t_(std::forward<F>(f), std::forward<Args>(args)...)
    {
    }

    jthread(jthread&&) = default;
    jthread& operator=(jthread&& rhs) noexcept
    {
        if (t_.joinable())
            t_.join();
        t_ = std::move(rhs.t_);
        return *this;
    }

    ~jthread()
    {
        if (t_.joinable())
            t_.join();
    }

    void join() { t_.join(); }
    bool joinable() const { return t_.joinable(); }
    std::thread::id get_id() const { return t_.get_id(); }

private:
    std::thread t_;
};
#else
#include <stop_token>
using jthread = std::jthread;
#endif
