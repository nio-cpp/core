#pragma once

#include <chrono>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>

namespace nio::core
{

using ts_t = std::chrono::system_clock::time_point;

struct local_time_t
{
    long long year;
    unsigned month; // 1-12
    unsigned day;
    unsigned weekday; // 0 is Sunday
    unsigned hh;
    unsigned mm;
    unsigned ss;
    int offset_min;
};

// in the zone of the process
local_time_t local_time_of(std::chrono::sys_seconds sec);

inline constexpr std::size_t stamp_size = sizeof("Sat Oct 31 23:58:38.000 2026 +0300") - 1;
inline constexpr std::size_t stamp_ms_pos = sizeof("Sat Oct 31 23:58:38.") - 1;

// Milliseconds are zeros; years 1000-9999
void write_stamp(std::span<char, stamp_size> out, const local_time_t& t);

// write_stamp() of `sec`, cached per thread, valid until the next call in the thread
std::string_view stamp_of_second(std::chrono::sys_seconds sec);

// "Sat Oct 31 23:58:38.123 2026 +0300"
void append_ts(std::string& out, ts_t time);

std::string to_string(ts_t time);

std::string ts_str_now();

// cheaper than system_clock::now(), down to the kernel tick (1-4 ms)
ts_t now_coarse();

}
