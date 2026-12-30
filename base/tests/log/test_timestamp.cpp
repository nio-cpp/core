#include <algorithm>
#include <array>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "jthread.hpp"
#include "nio/core/log/backend.hpp"
#include "nio/core/log/common.hpp"
#include "nio/core/log/config.hpp"
#include "utils/process_id.hpp"

namespace
{

using namespace std::chrono;
using nio::core::local_time_t;
using nio::core::ts_t;

constexpr sys_seconds base = sys_days { 2026y / October / 31 } + hours(20) + minutes(58) + seconds(38);

// The local time of the moment, independently of the library
struct local_ref_t
{
    sys_seconds shifted; // the local time as if it were UTC
    int offset_min;
};

local_ref_t local_ref(sys_seconds sec)
{
#if defined(NIO_LOG_HAS_STD_CHRONO_TZ)
    const seconds offset = current_zone()->get_info(sec).offset;
#else
    // no tz database in libc++ of Apple: the C library gives the reference
    const std::time_t t = system_clock::to_time_t(sec);
    std::tm tm {};
    ::localtime_r(&t, &tm);
    const seconds offset { tm.tm_gmtoff };
#endif
    return { sec + offset, static_cast<int>(offset / minutes { 1 }) };
}

// The stamp built by std::chrono, independently of the library
std::string reference_ts(ts_t tp)
{
    const auto ms_tp = floor<milliseconds>(tp);
    const auto sec = floor<seconds>(ms_tp);
    const auto [local, off] = local_ref(sec);
    return std::format("{:%a %b %d %H:%M:%S}.{:03d} {:%Y} {}{:02d}{:02d}",
        local, (ms_tp - sec).count(), local, off < 0 ? '-' : '+', std::abs(off) / 60, std::abs(off) % 60);
}

std::vector<sys_seconds> offset_edges_near(sys_seconds at)
{
#if defined(NIO_LOG_HAS_STD_CHRONO_TZ)
    const auto info = current_zone()->get_info(at);
    return { info.begin, info.end };
#else
    const auto offset_at = [](sys_seconds s) { return local_ref(s).offset_min; };
    std::vector<sys_seconds> out;
    for (sys_seconds lo = at - days(366); lo < at + days(366); lo += days(1)) {
        sys_seconds hi = lo + days(1);
        if (offset_at(lo) == offset_at(hi))
            continue;
        const int before = offset_at(lo);
        while (hi - lo > seconds(1)) {
            const sys_seconds mid = lo + (hi - lo) / 2;
            (offset_at(mid) == before ? lo : hi) = mid;
        }
        out.push_back(hi);
    }
    return out;
#endif
}

// In the order a cache of the second can be wrong: the same second, the next one, steps back, far jumps
std::vector<ts_t> tricky_moments()
{
    return {
        base,
        base + milliseconds(1),
        base + milliseconds(999),
        base + seconds(1),
        base + seconds(1) + milliseconds(500),
        base,
        base - seconds(1) + milliseconds(7),
        base + days(1),
        base + days(1),
        sys_days { 2026y / January / 1 } + hours(0),
        sys_days { 2026y / January / 1 } - milliseconds(1),
        sys_days { 2000y / February / 29 } + hours(12) + minutes(34) + seconds(56) + milliseconds(789),
        sys_days { 1969y / December / 31 } + hours(23) + minutes(59) + seconds(59) + milliseconds(999),
        base,
    };
}

std::vector<ts_t> offset_change_moments()
{
    std::vector<ts_t> out;
    for (const auto edge : offset_edges_near(base)) {
        // older changes differ between the tz database of libstdc++ and the one of localtime_r()
        if (edge < base - years(10) || edge > base + years(10))
            continue;
        for (const int k : { -2, -1, 0, 1, -2, 1, -1, 0, 2, -1 })
            out.push_back(edge + seconds(k) + milliseconds(123));
    }
    return out;
}

std::string stamp_of(const local_time_t& t)
{
    std::array<char, nio::core::stamp_size> buf;
    nio::core::write_stamp(buf, t);
    return std::string(buf.begin(), buf.end());
}

}

TEST(WriteStamp, ExactText)
{
    EXPECT_EQ(stamp_of({ 2026, 10, 31, 6, 23, 58, 38, 180 }), "Sat Oct 31 23:58:38.000 2026 +0300");
    EXPECT_EQ(stamp_of({ 1969, 12, 31, 3, 23, 59, 59, -210 }), "Wed Dec 31 23:59:59.000 1969 -0330");
    EXPECT_EQ(stamp_of({ 2026, 1, 5, 1, 0, 0, 0, 345 }), "Mon Jan 05 00:00:00.000 2026 +0545");
    EXPECT_EQ(stamp_of({ 2000, 2, 29, 2, 12, 34, 56, -30 }), "Tue Feb 29 12:34:56.000 2000 -0030");
    EXPECT_EQ(stamp_of({ 2026, 6, 1, 1, 9, 8, 7, 0 }), "Mon Jun 01 09:08:07.000 2026 +0000");
}

TEST(LocalTime, MatchesChrono)
{
    for (const auto tp : tricky_moments()) {
        const auto sec = floor<seconds>(tp);
        const auto [local, off] = local_ref(sec);
        const auto day = floor<days>(local);
        const year_month_day ymd { day };
        const hh_mm_ss hms { local - day };

        const local_time_t got = nio::core::local_time_of(sec);
        EXPECT_EQ(got.year, static_cast<int>(ymd.year()));
        EXPECT_EQ(got.month, static_cast<unsigned>(ymd.month()));
        EXPECT_EQ(got.day, static_cast<unsigned>(ymd.day()));
        EXPECT_EQ(got.weekday, weekday { day }.c_encoding());
        EXPECT_EQ(got.hh, hms.hours().count());
        EXPECT_EQ(got.mm, hms.minutes().count());
        EXPECT_EQ(got.ss, hms.seconds().count());
        EXPECT_EQ(got.offset_min, off);
    }
}

TEST(Timestamp, MatchesReferenceInTrickyOrder)
{
    for (const auto tp : tricky_moments())
        EXPECT_EQ(nio::core::to_string(tp), reference_ts(tp));
}

TEST(Timestamp, MatchesReferenceAcrossOffsetChanges)
{
    for (const auto tp : offset_change_moments())
        EXPECT_EQ(nio::core::to_string(tp), reference_ts(tp));
}

TEST(Timestamp, AppendsToExistingText)
{
    const auto tp = base + milliseconds(42);
    std::string out = "[";
    nio::core::append_ts(out, tp);
    EXPECT_EQ(out, "[" + reference_ts(tp));
}

TEST(Timestamp, ThreadsKeepTheirOwnSecond)
{
    std::vector<jthread> threads;
    std::vector<std::vector<std::string>> results(4);
    for (int t = 0; t < 4; ++t) {
        threads.emplace_back([t, &results] {
            for (int i = 0; i < 1000; ++i) {
                // every thread walks its own seconds, so a shared cache would give others' stamps
                const auto tp = base + seconds(t * 10 + i % 3) + milliseconds(i);
                if (nio::core::to_string(tp) != reference_ts(tp))
                    results[t].push_back(nio::core::to_string(tp));
            }
        });
    }
    threads.clear();
    for (const auto& r : results)
        EXPECT_TRUE(r.empty()) << r.front();
}

TEST(AppendLine, Layout)
{
    const auto tp = base + milliseconds(42);
    std::string out = "keep:";
    nio::core::log::append_file_line(out, nio::core::log::level::warn, tp, "msg");
    EXPECT_EQ(out, "keep:[" + reference_ts(tp) + "][warn]     msg\n");

    out.clear();
    nio::core::log::append_file_line(out, nio::core::log::level::error, tp, "");
    EXPECT_EQ(out, "[" + reference_ts(tp) + "][error]    \n");
}

#ifdef __unix__
TEST(SyslogTimestamp, MatchesLocaltime)
{
    for (const auto tp : tricky_moments()) {
        const std::time_t t = system_clock::to_time_t(tp);
        std::tm tm {};
        ::localtime_r(&t, &tm);
        char expected[32];
        // the C locale of the test process: %b gives the English month as in the packet
        std::strftime(expected, sizeof(expected), "%b %e %H:%M:%S", &tm);

        std::string out;
        nio::core::log::internal::append_syslog_ts(out, t);
        EXPECT_EQ(out, expected);
    }
}

TEST(SyslogPacket, Layout)
{
    const std::time_t t = system_clock::to_time_t(base);
    std::string ts;
    nio::core::log::internal::append_syslog_ts(ts, t);
    EXPECT_EQ(nio::core::log::internal::syslog_packet(14, t, "svc", "hello"), std::format("<14>{} svc[{}]: hello", ts, utils::process_id()));
}
#endif

TEST(UniteFile, LinesOfThreadsAreWhole)
{
    // the unite file is opened once per process: the only test that writes to it
    const auto path = std::filesystem::temp_directory_path() / std::format("nio-log-test-{}.log", utils::process_id());
    std::filesystem::remove(path);
    nio::core::log::set_unite_file_path(path.string());

    const std::array<std::string, 4> bodies { std::string(37, 'a'), std::string(50, 'b'), std::string(63, 'c'), std::string(76, 'd') };
    {
        std::vector<jthread> threads;
        for (const auto& body : bodies)
            threads.emplace_back([&body] {
                for (int i = 0; i < 20000; ++i)
                    nio::core::log::sink::unite_file(nio::core::log::level::info, body);
            });
    }
    nio::core::log::sink::unite_file_with_flush(nio::core::log::level::error, "last");

    std::vector<std::string> lines;
    {
        std::ifstream in(path);
        for (std::string line; std::getline(in, line);)
            lines.push_back(std::move(line));
    }
    // the sink keeps the unite file open till the process exits: Windows refuses to remove it, the file stays in temp
    std::error_code ignored;
    std::filesystem::remove(path, ignored);

    // the sink reads the clock itself: everything but the stamp is compared
    constexpr std::size_t after_stamp = 1 + nio::core::stamp_size;
    ASSERT_EQ(lines.size(), bodies.size() * 20000 + 1);
    std::size_t torn = 0;
    for (std::size_t i = 0; i + 1 < lines.size(); ++i) {
        const std::string& line = lines[i];
        const bool whole = line.size() > after_stamp && line.front() == '['
            && std::ranges::any_of(bodies, [&](const std::string& body) { return line.substr(after_stamp) == "][info]     " + body; });
        torn += whole ? 0 : 1;
    }
    EXPECT_EQ(torn, 0u);
    EXPECT_EQ(lines.back().substr(after_stamp), "][error]    last");
}

TEST(NowCoarse, CloseToSystemClock)
{
    const auto precise = system_clock::now();
    const auto coarse = nio::core::now_coarse();
    // the kernel tick is at most a few milliseconds
    EXPECT_LT(abs(coarse - precise), milliseconds(50));
}
