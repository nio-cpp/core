#include "nio/core/time/timestamp.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <ctime>
#include <exception>

namespace nio::core
{

namespace
{
    static constexpr std::array<std::string_view, 7> wd_str { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static constexpr std::array<std::string_view, 12> mo_str { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

    char digit(long long v)
    {
        return static_cast<char>('0' + v % 10);
    }
}

#if defined(NIO_LOG_HAS_STD_CHRONO_TZ)
local_time_t local_time_of(std::chrono::sys_seconds sec)
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    thread_local std::chrono::sys_info info {};
    thread_local bool valid = false;
    if (!valid || sec < info.begin || sec >= info.end) {
        info = zone->get_info(sec);
        valid = true;
    }

    const long long local = (sec + info.offset).time_since_epoch().count();
    // floor: negative before 1970
    const long long days = local >= 0 ? local / 86400 : (local - 86399) / 86400;
    const long long day_sec = local - days * 86400;

    // civil_from_days: https://howardhinnant.github.io/date_algorithms.html#civil_from_days
    const long long z = days + 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const long long doe = z - era * 146097;
    const long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const long long mp = (5 * doy + 2) / 153;
    const auto month = static_cast<unsigned>(mp < 10 ? mp + 3 : mp - 9);

    return {
        .year = yoe + era * 400 + (month <= 2 ? 1 : 0),
        .month = month,
        .day = static_cast<unsigned>(doy - (153 * mp + 2) / 5 + 1),
        .weekday = static_cast<unsigned>(((days + 4) % 7 + 7) % 7), // 1970-01-01 is Thursday
        .hh = static_cast<unsigned>(day_sec / 3600),
        .mm = static_cast<unsigned>(day_sec % 3600 / 60),
        .ss = static_cast<unsigned>(day_sec % 60),
        .offset_min = static_cast<int>(info.offset / std::chrono::minutes { 1 }),
    };
}
#elif defined(__unix__) || defined(__APPLE__)
local_time_t local_time_of(std::chrono::sys_seconds sec)
{
    const auto raw_time = std::chrono::system_clock::to_time_t(sec);

    std::tm tm {};
    if (::localtime_r(&raw_time, &tm) == nullptr) {
        std::terminate();
    }

    return {
        .year = tm.tm_year + 1900,
        .month = static_cast<unsigned>(tm.tm_mon + 1),
        .day = static_cast<unsigned>(tm.tm_mday),
        .weekday = static_cast<unsigned>(tm.tm_wday),
        .hh = static_cast<unsigned>(tm.tm_hour),
        .mm = static_cast<unsigned>(tm.tm_min),
        .ss = static_cast<unsigned>(tm.tm_sec),
        .offset_min = static_cast<int>(tm.tm_gmtoff / 60),
    };
}
#else
#error "std::chrono timezone API is unavailable and no fallback is implemented for this platform"
#endif

void write_stamp(std::span<char, stamp_size> out, const local_time_t& t)
{
    const auto wd = wd_str[t.weekday];
    const auto mo = mo_str[t.month - 1];
    const unsigned off = static_cast<unsigned>(std::abs(t.offset_min));
    const std::array<char, stamp_size> text {
        wd[0],
        wd[1],
        wd[2],
        ' ',
        mo[0],
        mo[1],
        mo[2],
        ' ',
        digit(t.day / 10),
        digit(t.day),
        ' ',
        digit(t.hh / 10),
        digit(t.hh),
        ':',
        digit(t.mm / 10),
        digit(t.mm),
        ':',
        digit(t.ss / 10),
        digit(t.ss),
        '.',
        '0',
        '0',
        '0',
        ' ',
        digit(t.year / 1000),
        digit(t.year / 100),
        digit(t.year / 10),
        digit(t.year),
        ' ',
        t.offset_min < 0 ? '-' : '+',
        digit(off / 60 / 10),
        digit(off / 60),
        digit(off % 60 / 10),
        digit(off % 60),
    };
    std::ranges::copy(text, out.begin());
}

std::string_view stamp_of_second(std::chrono::sys_seconds sec)
{
    struct cache_t
    {
        std::chrono::sys_seconds sec {};
        bool valid = false;
        std::array<char, stamp_size> text {};
    };
    thread_local cache_t cache;

    // a step of the clock back invalidates the cache too
    if (!cache.valid || sec != cache.sec) {
        write_stamp(cache.text, local_time_of(sec));
        cache.sec = sec;
        cache.valid = true;
    }
    return std::string_view(cache.text.data(), cache.text.size());
}

void append_ts(std::string& out, ts_t tp)
{
    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(tp);
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);
    const auto ms = (now_ms - now_sec).count();

    const std::size_t at = out.size();
    out += stamp_of_second(now_sec);
    out[at + stamp_ms_pos] = digit(ms / 100);
    out[at + stamp_ms_pos + 1] = digit(ms / 10);
    out[at + stamp_ms_pos + 2] = digit(ms);
}

std::string to_string(ts_t time)
{
    std::string out;
    append_ts(out, time);
    return out;
}

std::string ts_str_now()
{
    return to_string(std::chrono::system_clock::now());
}

ts_t now_coarse()
{
#ifdef __linux__
    timespec t {};
    ::clock_gettime(CLOCK_REALTIME_COARSE, &t);
    return ts_t { std::chrono::duration_cast<ts_t::duration>(std::chrono::seconds { t.tv_sec } + std::chrono::nanoseconds { t.tv_nsec }) };
#else
    return std::chrono::system_clock::now();
#endif
}

}
