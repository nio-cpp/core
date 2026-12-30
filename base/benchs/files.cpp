
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>

#include <unistd.h>

#include <nio/core/log.hpp>
#include <nio/core/log/backend.hpp>
#include <nio/core/log/common.hpp>
#include <nio/core/log/config.hpp>
#include <nio/core/log/scoped_file.hpp>

#include <benchmark/benchmark.h>

using namespace nio::core::log;

namespace
{

std::string thread_log_filename()
{
    return std::format("./{}.thread_log", ::gettid());
}

void BM_raw_file_write(benchmark::State& state)
{
    const int msg_len = static_cast<int>(state.range(0));

    const std::string path = thread_log_filename();
    std::ofstream out(path, std::ios::app | std::ios::binary);

    for (auto _ : state) {
        std::string msg = std::format("buffered log message: {}", std::string("x", 32));
        out.write(msg.data(), msg.size());
        out.put('\n');
    }

    out.flush();
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * msg_len);

    std::filesystem::remove(path);
}

void BM_file_log(benchmark::State& state)
{
    const int msg_len = static_cast<int>(state.range(0));
    std::string filler(msg_len - 32, 'x');

    set_direct_sink_fn(sink::per_thread_file);
    set_log_level(level::debug);

    for (auto _ : state) {
        NIO_LOG_INFO("buffered log message: {}", filler);
    }

    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * msg_len);

    std::filesystem::remove(thread_log_filename());
}

void BM_unite_file_devnull(benchmark::State& state)
{
    set_unite_file_path("/dev/null");
    set_direct_sink_fn(sink::unite_file);
    set_log_level(level::debug);

    for (auto _ : state) {
        NIO_LOG_INFO("Connecting to {}:{}", std::string_view("example.com"), 443);
    }
}

// The path of unite_file with a new second every `period` lines (0: never): the cache of the stamp misses on 1/period
void BM_unite_file_misses(benchmark::State& state)
{
    set_unite_file_path("/dev/null");
    const long period = state.range(0);
    const auto base = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    std::string line;
    long i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(std::chrono::system_clock::now()); // the sink reads the clock
        const auto time = base + std::chrono::seconds(period == 0 ? 0 : i / period) + std::chrono::milliseconds(i % 1000);
        line.clear();
        append_file_line(line, level::info, time, std::format("Connecting to {}:{}", std::string_view("example.com"), 443));
        internal::get_unite_file().write(line);
        ++i;
    }
}

void miss_periods(benchmark::Benchmark* b)
{
    b->ArgName("period");
    for (long p : { 1, 10, 100, 0 })
        b->Arg(p);
}
}

BENCHMARK(BM_raw_file_write)->Arg(64);
BENCHMARK(BM_file_log)->Arg(64);
BENCHMARK(BM_unite_file_devnull);
BENCHMARK(BM_unite_file_devnull)->Threads(4);
BENCHMARK(BM_unite_file_misses)->Apply(miss_periods);
BENCHMARK(BM_unite_file_misses)->Apply(miss_periods)->Threads(4);

BENCHMARK_MAIN();
