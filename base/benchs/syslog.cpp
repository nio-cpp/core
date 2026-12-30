#include <chrono>
#include <ctime>
#include <format>
#include <string>
#include <vector>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <nio/core/log.hpp>
#include <nio/core/log/backend.hpp>

#include <syslog.h>

#include "benchmark/benchmark.h"

using namespace nio::core::log;

static void BM_raw_syslog(benchmark::State& state)
{
    const int msg_len = static_cast<int>(state.range(0));
    std::string msg(msg_len, 'x');

    ::openlog("raw", LOG_PID | LOG_CONS, LOG_USER);

    for (auto _ : state) {
        ::syslog(LOG_INFO, "%.*s", msg_len, msg.c_str());
    }

    ::closelog();

    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * msg_len);
}

static void BM_syslog_direct_sink(benchmark::State& state)
{
    const int msg_len = static_cast<int>(state.range(0));
    std::string filler(msg_len - 32, 'x'); // room for format args

    set_direct_sink_fn(sink::syslog);

    for (auto _ : state) {
        NIO_LOG(info, "benchmark message: {}", filler);
    }

    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * msg_len);
}

BENCHMARK(BM_raw_syslog)->Arg(64)->Arg(128)->Arg(256)->Arg(512)->Iterations(1000);
BENCHMARK(BM_syslog_direct_sink)->Arg(64)->Arg(128)->Arg(256)->Arg(512)->Iterations(1000);

// A new second every `period` lines: the cache misses on 1/period of them
static void BM_syslog_header_time(benchmark::State& state)
{
    const long period = state.range(0);
    std::vector<std::time_t> times;
    const std::time_t base = ::time(nullptr);
    for (long i = 0; i < (1 << 16); ++i)
        times.push_back(base + (period == 0 ? 0 : i / period));

    std::string out;
    std::size_t i = 0;
    for (auto _ : state) {
        out.clear();
        internal::append_syslog_ts(out, times[i]);
        benchmark::DoNotOptimize(out.data());
        i = (i + 1) % times.size();
    }
    state.SetLabel(period == 0 ? "misses 0%" : std::format("misses {:g}%", 100.0 / static_cast<double>(period)));
}

static void syslog_miss_periods(benchmark::Benchmark* b)
{
    b->ArgName("period");
    for (long p : { 1, 2, 10, 100, 0 })
        b->Arg(p);
}

// The path of sink::syslog with a new second every `period` lines (0: never), the packet sent to /dev/log
static void BM_syslog_misses(benchmark::State& state)
{
    thread_local const int fd = [] {
        const int s = ::socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
        sockaddr_un addr {};
        addr.sun_family = AF_UNIX;
        std::snprintf(addr.sun_path, sizeof(addr.sun_path), "/dev/log");
        ::connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
        return s;
    }();
    const long period = state.range(0);
    const std::time_t base = ::time(nullptr);
    long i = 0;
    for (auto _ : state) {
        const std::time_t t = base + (period == 0 ? 0 : i / period);
        const std::string msg = std::format("Connecting to {}:{}", std::string_view("example.com"), 443);
        const std::string_view packet = internal::syslog_packet(LOG_USER | internal::level_to_syslog_priority(level::info), t, "bench-nio-log", msg);
        benchmark::DoNotOptimize(::send(fd, packet.data(), packet.size(), MSG_NOSIGNAL));
        ++i;
    }
}

BENCHMARK(BM_syslog_header_time)->Apply(syslog_miss_periods);
BENCHMARK(BM_syslog_header_time)->Apply(syslog_miss_periods)->Threads(4);
BENCHMARK(BM_syslog_direct_sink)->Arg(64)->Iterations(1000)->Threads(4);
BENCHMARK(BM_syslog_misses)->Apply(syslog_miss_periods)->Iterations(5000);
BENCHMARK(BM_syslog_misses)->Apply(syslog_miss_periods)->Iterations(5000)->Threads(4);
