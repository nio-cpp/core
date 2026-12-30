#pragma once

#include <ranges>
#include <string>
#include <string_view>

#include <sys/poll.h>

namespace nio::os::posix::poll_utils
{

inline constexpr bool is(short events, short flag) noexcept
{
    events = (events & flag);
    return events != 0;
}

inline constexpr bool not_(short events, short flag) noexcept
{
    return events != 0 && !is(events, flag);
}

inline constexpr void drop_event(short* events, short event) noexcept
{
    *events = *events & ~event;
}

inline constexpr bool should_wake_reader(short events) noexcept
{
    if (events == 0) {
        return false;
    }
    if (is(events, POLLIN)) {
        return true;
    }
    if (is(events, POLLOUT)) {
        return false;
    }
    return true;
}

inline constexpr bool should_wake_writer(short events) noexcept
{
    if (events == 0) {
        return false;
    }
    if (is(events, POLLOUT)) {
        return true;
    }
    if (is(events, POLLIN)) {
        return false;
    }
    return true;
}

inline constexpr bool is_expected(short events) noexcept
{
    return events == 0 || is(events, POLLIN) || is(events, POLLOUT);
}

inline constexpr std::string_view to_string_view(short events) noexcept
{
#define case(EVENT)     \
    if (events & EVENT) \
    return #EVENT

    case(POLLIN);
    case(POLLPRI);
    case(POLLOUT);

#if defined(__USE_XOPEN) || defined(__USE_XOPEN2K8)
    case(POLLRDNORM);
    case(POLLRDBAND);
    case(POLLWRNORM);
    case(POLLWRBAND);
#endif

#ifdef __USE_GNU
    case(POLLMSG);
    case(POLLREMOVE);
    case(POLLRDHUP);
#endif

    case(POLLERR);
    case(POLLHUP);
    case(POLLNVAL);

    return "UNKNOWN";
}

namespace debug {   
    inline std::string events_to_string(short events)
{
    if (events == 0)
        return "0";

    std::string out;
    auto add = [&](const char* name) {
        if (!out.empty())
            out += " | ";
        out += name;
    };

    if (events & POLLIN)
        add("POLLIN");
    if (events & POLLPRI)
        add("POLLPRI");
    if (events & POLLOUT)
        add("POLLOUT");

#if defined(__USE_XOPEN) || defined(__USE_XOPEN2K8)
    if (events & POLLRDNORM)
        add("POLLRDNORM");
    if (events & POLLRDBAND)
        add("POLLRDBAND");
    if (events & POLLWRNORM)
        add("POLLWRNORM");
    if (events & POLLWRBAND)
        add("POLLWRBAND");
#endif

#ifdef __USE_GNU
    if (events & POLLMSG)
        add("POLLMSG");
    if (events & POLLREMOVE)
        add("POLLREMOVE");
    if (events & POLLRDHUP)
        add("POLLRDHUP");
#endif

    if (events & POLLERR)
        add("POLLERR");
    if (events & POLLHUP)
        add("POLLHUP");
    if (events & POLLNVAL)
        add("POLLNVAL");

    return out;

#undef case
}

struct pfd {
    int fd;
    std::string events;
    std::string revents;
};

inline pfd to_debug_pfd(const pollfd& p) {
    return pfd {
        .fd = p.fd,
        .events = events_to_string(p.events),
        .revents =  events_to_string(p.revents),
    };
}

inline constexpr auto transform = std::ranges::views::transform(to_debug_pfd);

}


}
