#include "nio/core/log/common.hpp"

#include <chrono>
#include <format>
#include <string>
#include <vector>

#include <benchmark/benchmark.h>

#include "nio/core/log/backend.hpp"

static constexpr std::size_t log_buf_size = sizeof("Mon Jan 03 12:34:56.000 2024 +0530") + 29;

#define BENCH_TIME(X)                            \
    static void BM_##X(benchmark::State& state)  \
    {                                            \
        for (auto _ : state) {                   \
            benchmark::DoNotOptimize(now_##X()); \
        }                                        \
    }                                            \
    BENCHMARK(BM_##X)

inline std::string_view now_cformat()
{
    std::time_t t = std::time(nullptr);
    if (t == -1)
        std::terminate();

    std::tm tm = {};

#if defined(_WIN32) && !defined(__CYGWIN__)
    if (localtime_s(&tm, &t) != 0)
        std::terminate();
#else
    if (!localtime_r(&t, &tm))
        std::terminate();
#endif

    thread_local std::array<char, 100> arr {};
    std::size_t n = std::strftime(arr.data(), arr.size(), "%c %Z", &tm);
    if (n == 0)
        std::terminate();

    return std::string_view(arr.data(), n);
}

std::string now_fmt()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    return std::format("{:%H:%M:%S}", std::chrono::zoned_time { zone, std::chrono::system_clock::now() });
}

std::string now_fmt_detailed()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    auto now = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    auto ms = (now - std::chrono::floor<std::chrono::seconds>(now)).count();
    std::chrono::zoned_time zt { zone, std::chrono::floor<std::chrono::seconds>(now) };
    return std::format("{:%a %b %d %H:%M:%S}.{:03d} {:%Y %z}", zt, ms, zt);
}

std::string now_fmt_detailed2()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);
    const auto ms = (now_ms - now_sec).count();
    std::chrono::zoned_time zt { zone, now_sec };
    return std::format("{:%a %b %d %H:%M:%S}.{:03d} {:%Y %z}", zt, ms, zt);
}

std::string now_fmt_detailed3()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);
    const auto ms = (now_ms - now_sec).count();
    const auto info = zone->get_info(now_sec);
    return std::format("{:%a %b %d %H:%M:%S}.{:03d} {:%Y} {:+03d}{:02d}",
        std::chrono::zoned_time { zone, now_sec }, ms,
        std::chrono::zoned_time { zone, now_sec },
        info.offset / std::chrono::hours(1),
        std::abs((info.offset % std::chrono::hours(1)).count() / 60));
}

std::string now_fmt_detailed4()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);
    const auto ms = (now_ms - now_sec).count();
    const auto info = zone->get_info(now_sec);
    const auto offset = info.offset;
    const auto local = std::chrono::zoned_time { zone, now_sec };
    const int off_h = offset / std::chrono::hours { 1 };
    return std::format("{:%a %b %d %H:%M:%S}.{:03d} {:%Y} {:+03d}00", local, ms, local, off_h);
}

std::string now_fmt_detailed5()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);
    const auto ms = (now_ms - now_sec).count();
    const auto info = zone->get_info(now_sec);
    const int off_h = info.offset / std::chrono::hours { 1 };
    const auto local = std::chrono::zoned_time { zone, now_sec };
    return std::format("{0:%a %b %d %H:%M:%S}.{1:03d} {0:%Y} {2:+03d}00", local, ms, off_h);
}

std::string now_fmt_detailed6()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);
    const auto ms = (now_ms - now_sec).count();
    const auto info = zone->get_info(now_sec);
    const auto local = (now_sec + info.offset).time_since_epoch();

    const auto days_total = std::chrono::floor<std::chrono::days>(local);
    std::chrono::year_month_day ymd { std::chrono::sys_days { days_total } };
    std::chrono::hh_mm_ss hms { local - days_total };
    std::chrono::weekday wd { std::chrono::sys_days { days_total } };

    static constexpr std::array<std::string_view, 7> wd_str { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static constexpr std::array<std::string_view, 12> mo_str { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

    const int off_h = info.offset / std::chrono::hours { 1 };

    return std::format("{} {} {:02d} {:02d}:{:02d}:{:02d}.{:03d} {} {:+03d}00",
        wd_str[wd.c_encoding()],
        mo_str[static_cast<unsigned>(ymd.month()) - 1],
        static_cast<unsigned>(ymd.day()),
        hms.hours().count(), hms.minutes().count(), hms.seconds().count(), ms,
        static_cast<int>(ymd.year()),
        off_h);
}

std::string now_fmt_detailed7()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);
    const auto ms = (now_ms - now_sec).count();
    const auto info = zone->get_info(now_sec);
    const auto local = (now_sec + info.offset).time_since_epoch();

    const auto days_total = std::chrono::floor<std::chrono::days>(local);
    std::chrono::year_month_day ymd { std::chrono::sys_days { days_total } };
    std::chrono::hh_mm_ss hms { local - days_total };
    std::chrono::weekday wd { std::chrono::sys_days { days_total } };

    static constexpr std::array<std::string_view, 7> wd_str { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static constexpr std::array<std::string_view, 12> mo_str { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

    const auto off_dur = info.offset;
    const int off_h = off_dur / std::chrono::hours { 1 };
    const int off_m = std::abs((off_dur % std::chrono::hours { 1 }) / std::chrono::minutes { 1 });

    // SSO: strings up to ~15-22 bytes do not allocate, ours is ~35 bytes and does
    // pre-size + format_to avoids that
    std::string result(log_buf_size, '\0');
    auto end = std::format_to(result.data(),
        "{} {} {:02d} {:02d}:{:02d}:{:02d}.{:03d} {} {:+03d}{:02d}",
        wd_str[wd.c_encoding()],
        mo_str[static_cast<unsigned>(ymd.month()) - 1],
        static_cast<unsigned>(ymd.day()),
        hms.hours().count(), hms.minutes().count(), hms.seconds().count(), ms,
        static_cast<int>(ymd.year()),
        off_h, off_m);
    result.resize(end - result.data());
    return result;
}

std::string now_fmt_detailed8()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);
    const auto ms = (now_ms - now_sec).count();
    const auto info = zone->get_info(now_sec);
    const auto local = (now_sec + info.offset).time_since_epoch();

    const auto days_total = std::chrono::floor<std::chrono::days>(local);
    std::chrono::year_month_day ymd { std::chrono::sys_days { days_total } };
    std::chrono::hh_mm_ss hms { local - days_total };
    std::chrono::weekday wd { std::chrono::sys_days { days_total } };

    static constexpr std::array<std::string_view, 7> wd_str { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static constexpr std::array<std::string_view, 12> mo_str { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

    const auto off_dur = info.offset;
    const int off_h = off_dur / std::chrono::hours { 1 };
    const int off_m = std::abs((off_dur % std::chrono::hours { 1 }) / std::chrono::minutes { 1 });

    thread_local char buf[log_buf_size];
    const auto end = std::format_to(buf,
        "{} {} {:02d} {:02d}:{:02d}:{:02d}.{:03d} {} {:+03d}{:02d}",
        wd_str[wd.c_encoding()],
        mo_str[static_cast<unsigned>(ymd.month()) - 1],
        static_cast<unsigned>(ymd.day()),
        hms.hours().count(), hms.minutes().count(), hms.seconds().count(), ms,
        static_cast<int>(ymd.year()),
        off_h, off_m);
    return { buf, static_cast<size_t>(end - buf) };
}

std::string now_fmt_detailed9()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);
    const auto ms = (now_ms - now_sec).count();
    const auto info = zone->get_info(now_sec);

    const auto local_sec = (now_sec + info.offset).time_since_epoch().count();
    const auto off_dur = info.offset;
    const int off_h = off_dur / std::chrono::hours { 1 };
    const int off_m = std::abs((off_dur % std::chrono::hours { 1 }) / std::chrono::minutes { 1 });

    const auto day_sec = local_sec % 86400;
    const int hh = day_sec / 3600;
    const int mm = (day_sec % 3600) / 60;
    const int ss = day_sec % 60;

    // date: Hinnant's algorithm (no per-month division loop)
    const auto z = local_sec / 86400 + 719468;
    const auto era = (z >= 0 ? z : z - 146096) / 146097;
    const auto doe = z - era * 146097;
    const auto yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const auto y = static_cast<int>(yoe) + static_cast<int>(era) * 400;
    const auto doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const auto mp = (5 * doy + 2) / 153;
    const auto d = doy - (153 * mp + 2) / 5 + 1;
    const auto m = mp < 10 ? mp + 3 : mp - 9;
    const auto year = y + (m <= 2 ? 1 : 0);
    const auto wd_idx = (local_sec / 86400 + 4) % 7; // 1970-01-01 was a Thursday

    static constexpr std::array<std::string_view, 7> wd_str { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static constexpr std::array<std::string_view, 12> mo_str { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

    thread_local char buf[log_buf_size];
    const auto end = std::format_to(buf,
        "{} {} {:02d} {:02d}:{:02d}:{:02d}.{:03d} {} {:+03d}{:02d}",
        wd_str[wd_idx],
        mo_str[m - 1],
        static_cast<unsigned>(d),
        hh, mm, ss, ms,
        year,
        off_h, off_m);
    return { buf, static_cast<size_t>(end - buf) };
}

std::string now_fmt_detailed10()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    thread_local std::chrono::sys_info cached_info {};
    thread_local std::chrono::sys_seconds cache_until {};

    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);

    if (now_sec >= cache_until) {
        cached_info = zone->get_info(now_sec);
        cache_until = cached_info.end;
    }

    const auto ms = (now_ms - now_sec).count();
    const auto local = (now_sec + cached_info.offset).time_since_epoch();
    const auto off_dur = cached_info.offset;
    const int off_h = off_dur / std::chrono::hours { 1 };
    const int off_m = std::abs((off_dur % std::chrono::hours { 1 }) / std::chrono::minutes { 1 });

    const auto days_total = std::chrono::floor<std::chrono::days>(local);
    std::chrono::year_month_day ymd { std::chrono::sys_days { days_total } };
    std::chrono::hh_mm_ss hms { local - days_total };
    std::chrono::weekday wd { std::chrono::sys_days { days_total } };

    static constexpr std::array<std::string_view, 7> wd_str { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static constexpr std::array<std::string_view, 12> mo_str { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

    thread_local char buf[log_buf_size];
    const auto end = std::format_to(buf,
        "{} {} {:02d} {:02d}:{:02d}:{:02d}.{:03d} {} {:+03d}{:02d}",
        wd_str[wd.c_encoding()],
        mo_str[static_cast<unsigned>(ymd.month()) - 1],
        static_cast<unsigned>(ymd.day()),
        hms.hours().count(), hms.minutes().count(), hms.seconds().count(), ms,
        static_cast<int>(ymd.year()),
        off_h, off_m);
    return { buf, static_cast<size_t>(end - buf) };
}

std::string now_fmt_detailed11()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    thread_local std::chrono::sys_info cached_info {};
    thread_local std::chrono::sys_seconds cache_until {};

    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);

    if (now_sec >= cache_until) {
        cached_info = zone->get_info(now_sec);
        cache_until = cached_info.end;
    }

    const auto ms = (now_ms - now_sec).count();
    const auto local_sec = (now_sec + cached_info.offset).time_since_epoch().count();
    const auto off_dur = cached_info.offset;
    const int off_h = off_dur / std::chrono::hours { 1 };
    const int off_m = std::abs((off_dur % std::chrono::hours { 1 }) / std::chrono::minutes { 1 });

    const auto day_sec = local_sec % 86400;
    const int hh = day_sec / 3600;
    const int mm = (day_sec % 3600) / 60;
    const int ss = day_sec % 60;

    const auto z = local_sec / 86400 + 719468;
    const auto era = (z >= 0 ? z : z - 146096) / 146097;
    const auto doe = z - era * 146097;
    const auto yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const auto y = static_cast<int>(yoe) + static_cast<int>(era) * 400;
    const auto doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const auto mp = (5 * doy + 2) / 153;
    const auto d = doy - (153 * mp + 2) / 5 + 1;
    const auto m = mp < 10 ? mp + 3 : mp - 9;
    const auto year = y + (m <= 2 ? 1 : 0);
    const auto wd_idx = (local_sec / 86400 + 4) % 7;

    static constexpr std::array<std::string_view, 7> wd_str { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static constexpr std::array<std::string_view, 12> mo_str { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

    thread_local char buf[log_buf_size];
    const auto end = std::format_to(buf,
        "{} {} {:02d} {:02d}:{:02d}:{:02d}.{:03d} {} {:+03d}{:02d}",
        wd_str[wd_idx],
        mo_str[m - 1],
        static_cast<unsigned>(d),
        hh, mm, ss, ms,
        year,
        off_h, off_m);
    return { buf, static_cast<size_t>(end - buf) };
}

// By hand, sys_info kept while it covers the moment; years 1000-9999
static void no_fmt_into(char* p, const std::chrono::time_zone* zone, nio::core::ts_t tp)
{
    thread_local const std::chrono::time_zone* cached_zone = nullptr;
    thread_local std::chrono::sys_info cached_info {};

    const auto now_ms = std::chrono::floor<std::chrono::milliseconds>(tp);
    const auto now_sec = std::chrono::floor<std::chrono::seconds>(now_ms);

    if (zone != cached_zone || now_sec < cached_info.begin || now_sec >= cached_info.end) {
        cached_info = zone->get_info(now_sec);
        cached_zone = zone;
    }

    const auto ms = (now_ms - now_sec).count();
    const auto local_sec = (now_sec + cached_info.offset).time_since_epoch().count();

    // floor: negative before 1970
    const auto days = local_sec >= 0 ? local_sec / 86400 : (local_sec - 86399) / 86400;
    const auto day_sec = local_sec - days * 86400;
    const int hh = static_cast<int>(day_sec / 3600);
    const int mm = static_cast<int>(day_sec % 3600 / 60);
    const int ss = static_cast<int>(day_sec % 60);

    const auto z = days + 719468;
    const auto era = (z >= 0 ? z : z - 146096) / 146097;
    const auto doe = z - era * 146097;
    const auto yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const auto y = static_cast<int>(yoe) + static_cast<int>(era) * 400;
    const auto doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const auto mp = (5 * doy + 2) / 153;
    const auto d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    const auto m = mp < 10 ? mp + 3 : mp - 9;
    const auto year = y + (m <= 2 ? 1 : 0);
    const auto wd_idx = ((days + 4) % 7 + 7) % 7; // 1970-01-01 is Thursday

    const int off_min = static_cast<int>(cached_info.offset / std::chrono::minutes { 1 });
    const int aoff = std::abs(off_min);

    static constexpr std::array<std::string_view, 7> wd_str { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static constexpr std::array<std::string_view, 12> mo_str { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

    const auto wd = wd_str[wd_idx];
    const auto mo = mo_str[m - 1];
    p[0] = wd[0];
    p[1] = wd[1];
    p[2] = wd[2];
    p[3] = ' ';
    p[4] = mo[0];
    p[5] = mo[1];
    p[6] = mo[2];
    p[7] = ' ';
    p[8] = '0' + d / 10;
    p[9] = '0' + d % 10;
    p[10] = ' ';
    p[11] = '0' + hh / 10;
    p[12] = '0' + hh % 10;
    p[13] = ':';
    p[14] = '0' + mm / 10;
    p[15] = '0' + mm % 10;
    p[16] = ':';
    p[17] = '0' + ss / 10;
    p[18] = '0' + ss % 10;
    p[19] = '.';
    p[20] = '0' + ms / 100;
    p[21] = '0' + ms / 10 % 10;
    p[22] = '0' + ms % 10;
    p[23] = ' ';
    p[24] = '0' + year / 1000;
    p[25] = '0' + year / 100 % 10;
    p[26] = '0' + year / 10 % 10;
    p[27] = '0' + year % 10;
    p[28] = ' ';
    p[29] = off_min >= 0 ? '+' : '-';
    p[30] = '0' + aoff / 60 / 10;
    p[31] = '0' + aoff / 60 % 10;
    p[32] = '0' + aoff % 60 / 10;
    p[33] = '0' + aoff % 60 % 10;
}

static constexpr std::size_t no_fmt_size = sizeof("Mon Mar 30 16:43:53.365 2026 +0300") - 1;

static const std::chrono::time_zone* local_zone()
{
    thread_local const std::chrono::time_zone* zone { std::chrono::current_zone() };
    return zone;
}

std::string now_no_fmt1()
{
    thread_local char buf[log_buf_size];
    no_fmt_into(buf, local_zone(), std::chrono::system_clock::now());
    return std::string(buf, no_fmt_size);
}

std::string now_nio()
{
    return nio::core::ts_str_now();
}

// A new second every `period` lines: the cache misses on 1/period of them
static std::vector<nio::core::ts_t> moments(long period)
{
    constexpr std::size_t count = 1 << 16;
    std::vector<nio::core::ts_t> out;
    out.reserve(count);
    const auto base = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    for (std::size_t i = 0; i < count; ++i) {
        const long sec = period == 0 ? 0 : static_cast<long>(i) / period;
        out.push_back(base + std::chrono::seconds(sec) + std::chrono::milliseconds(static_cast<long>(i % 1000)));
    }
    return out;
}

static void misses_label(benchmark::State& state)
{
    const long period = state.range(0);
    state.SetLabel(period == 0 ? "misses 0%" : std::format("misses {:g}%", 100.0 / static_cast<double>(period)));
}

static void BM_append_ts(benchmark::State& state)
{
    const auto tps = moments(state.range(0));
    std::string out;
    std::size_t i = 0;
    for (auto _ : state) {
        out.clear();
        nio::core::append_ts(out, tps[i]);
        benchmark::DoNotOptimize(out.data());
        i = (i + 1) % tps.size();
    }
    misses_label(state);
}

static void BM_no_fmt(benchmark::State& state)
{
    const auto tps = moments(state.range(0));
    char buf[log_buf_size];
    std::size_t i = 0;
    for (auto _ : state) {
        no_fmt_into(buf, local_zone(), tps[i]);
        benchmark::DoNotOptimize(buf);
        i = (i + 1) % tps.size();
    }
    misses_label(state);
}

static void BM_clock_system_now(benchmark::State& state)
{
    for (auto _ : state)
        benchmark::DoNotOptimize(std::chrono::system_clock::now());
}

static void BM_clock_now_coarse(benchmark::State& state)
{
    for (auto _ : state)
        benchmark::DoNotOptimize(nio::core::now_coarse());
}

static void BM_append_file_line(benchmark::State& state)
{
    const auto tps = moments(state.range(0));
    std::string out;
    std::size_t i = 0;
    for (auto _ : state) {
        out.clear();
        nio::core::log::append_file_line(out, nio::core::log::level::info, tps[i], "Connecting to example.com:443");
        benchmark::DoNotOptimize(out.data());
        i = (i + 1) % tps.size();
    }
    misses_label(state);
}

static void miss_periods(benchmark::Benchmark* b)
{
    b->ArgName("period");
    for (long p : { 1, 2, 10, 100, 0 })
        b->Arg(p);
}

BENCH_TIME(cformat);
BENCH_TIME(fmt);
BENCH_TIME(fmt_detailed);
BENCH_TIME(fmt_detailed2);
BENCH_TIME(fmt_detailed3);
BENCH_TIME(fmt_detailed4);
BENCH_TIME(fmt_detailed5);
BENCH_TIME(fmt_detailed6);
BENCH_TIME(fmt_detailed7);
BENCH_TIME(fmt_detailed8);
BENCH_TIME(fmt_detailed9);
BENCH_TIME(fmt_detailed10);
BENCH_TIME(fmt_detailed11);
BENCH_TIME(nio);

BENCHMARK(BM_append_ts)->Apply(miss_periods);
BENCHMARK(BM_append_ts)->Apply(miss_periods)->Threads(4);
BENCHMARK(BM_no_fmt)->Apply(miss_periods);
BENCHMARK(BM_no_fmt)->Apply(miss_periods)->Threads(4);
BENCHMARK(BM_append_file_line)->Apply(miss_periods);
BENCHMARK(BM_clock_system_now);
BENCHMARK(BM_clock_now_coarse);
BENCH_TIME(no_fmt1);
