#pragma once

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <utility>

namespace nio::core
{

/*
A queue between threads

    core::mpmc_queue<job_t> jobs;

    // the one who waits
    while (std::optional<job_t> job = jobs.pop())
        run(*job);

    // the one who wakes
    jobs.push(std::move(job));
*/
template <typename T>
struct mpmc_queue
{
    enum struct push_e
    {
        closed,
        to_waiting, // a thread waits in pop() for it
        queued, // for a later pop()
    };

    mpmc_queue() = default;

    mpmc_queue(mpmc_queue&&) = delete;
    mpmc_queue& operator=(mpmc_queue&&) = delete;

    // `item` is moved from unless the queue is closed
    push_e push(T&& item)
    {
        std::lock_guard lock(mutex_);
        if (closed_) {
            return push_e::closed;
        }
        items_.push_back(std::move(item));
        // the waiting ones not yet woken take the items before it
        const bool waited = waiting_ >= items_.size();
        has_item_.notify_one();
        return waited ? push_e::to_waiting : push_e::queued;
    }

    // Waits for an item; none once the queue is closed
    std::optional<T> pop()
    {
        std::unique_lock lock(mutex_);
        ++waiting_;
        has_item_.wait(lock, [this] { return !items_.empty() || closed_; });
        --waiting_;
        return take();
    }

    // As pop(), at most `timeout`: none if nothing has come by then
    std::optional<T> pop_for(std::chrono::nanoseconds timeout)
    {
        std::unique_lock lock(mutex_);
        ++waiting_;
        has_item_.wait_for(lock, timeout, [this] { return !items_.empty() || closed_; });
        --waiting_;
        return take();
    }

    bool closed() const
    {
        std::lock_guard lock(mutex_);
        return closed_;
    }

    bool empty() const
    {
        std::lock_guard lock(mutex_);
        return items_.empty();
    }

    // Ends the waits and refuses push() from now on; returns what is left
    std::deque<T> close()
    {
        std::lock_guard lock(mutex_);
        closed_ = true;
        has_item_.notify_all();
        return std::exchange(items_, {});
    }

private:
    // Under mutex_
    std::optional<T> take()
    {
        if (items_.empty()) {
            return std::nullopt;
        }
        std::optional<T> item(std::move(items_.front()));
        items_.pop_front();
        return item;
    }

    mutable std::mutex mutex_;
    std::condition_variable has_item_;
    std::deque<T> items_;
    // the threads inside pop()/pop_for()
    std::size_t waiting_ = 0;
    bool closed_ = false;
};

}
