#include <chrono>
#include <iostream>
#include <map>
#include <random>
#include <string_view>
#include <thread>
#include <vector>

#include <nio/core/log.hpp>
#include <nio/core/log/backend.hpp>
#include <nio/core/log/config.hpp>

#include <getopt.h>

using namespace nio::core::log;

struct Config
{
    std::optional<nio::core::log::direct_sink_fn> sinker;
    std::optional<nio::core::log::level> log_level;
    size_t threads = 1;
    std::optional<std::string> per_thread_file_path;
    std::optional<std::string> unite_file_path;
    std::optional<std::string> file_mode;
};

void print_help()
{
    std::cout << "Usage: log_parser [options]\n";
    std::cout << "Options:\n";
    std::cout << "  --sinker <value>              Set the sink (e.g., std_out, std_err, std_out_colored, std_err_colored, per_thread_file, unite_file, per_thread_file_with_flush, unite_file_with_flush)\n";
    std::cout << "  --log_level <value>           Set the log level (e.g., trace, debug, info, warn, error, fatal)\n";
    std::cout << "  --threads <size_t>            Set number of threads (size_t > 0)\n";
    std::cout << "  --per_thread_file_path <path> Set the path for per-thread file\n";
    std::cout << "  --unite_file_path <path>      Set the path for unite file\n";
    std::cout << "  --file_mode <mode>            Set the file mode (e.g., append, write)\n";
    std::cout << "  -h, --help                    Show this help message\n";
    std::exit(0);
}

nio::core::log::direct_sink_fn parse_sinker(const std::string& sink_str)
{
    static const std::map<std::string, nio::core::log::direct_sink_fn> sink_map = {
        { "std_out", nio::core::log::sink::std_out },
        { "std_err", nio::core::log::sink::std_err },
        { "std_out_colored", nio::core::log::sink::std_out_colored },
        { "std_err_colored", nio::core::log::sink::std_err_colored },
        { "per_thread_file", nio::core::log::sink::per_thread_file },
        { "unite_file", nio::core::log::sink::unite_file },
        { "per_thread_file_with_flush", nio::core::log::sink::per_thread_file_with_flush },
        { "syslog", nio::core::log::sink::syslog<"nio-log-example"> },
        { "unite_file_with_flush", nio::core::log::sink::unite_file_with_flush }
    };

    auto it = sink_map.find(sink_str);
    if (it != sink_map.end()) {
        return it->second;
    } else {
        std::cerr << "Error: Invalid sink option: " << sink_str << "\n";
        std::exit(1);
    }
}

nio::core::log::level parse_log_level(const std::string& level_str)
{
    static const std::map<std::string, nio::core::log::level> level_map = {
        { "trace", nio::core::log::level::trace },
        { "debug", nio::core::log::level::debug },
        { "info", nio::core::log::level::info },
        { "warn", nio::core::log::level::warn },
        { "error", nio::core::log::level::error },
        { "fatal", nio::core::log::level::fatal }
    };

    auto it = level_map.find(level_str);
    if (it != level_map.end()) {
        return it->second;
    } else {
        std::cerr << "Error: Invalid log level: " << level_str << "\n";
        std::exit(1);
    }
}

size_t parse_threads(const std::string& threads_str)
{
    try {
        size_t threads = std::stoul(threads_str);
        if (threads == 0) {
            std::cerr << "Error: Number of threads must be greater than 0\n";
            std::exit(1);
        }
        return threads;
    } catch (const std::invalid_argument& e) {
        std::cerr << "Error: Invalid threads value: " << threads_str << "\n";
        std::exit(1);
    }
}

Config parse_arguments(int argc, char* argv[])
{
    static struct option long_options[] = {
        { "sinker", required_argument, nullptr, 's' },
        { "log_level", required_argument, nullptr, 'l' },
        { "threads", required_argument, nullptr, 't' },
        { "per_thread_file_path", required_argument, nullptr, 'p' },
        { "unite_file_path", required_argument, nullptr, 'u' },
        { "file_mode", required_argument, nullptr, 'f' },
        { "help", no_argument, nullptr, 'h' },
        { nullptr, 0, nullptr, 0 }
    };

    Config config;

    int option_index = 0;
    int c;

    while ((c = getopt_long(argc, argv, "s:l:t:p:u:f:h", long_options, &option_index)) != -1) {
        switch (c) {
            case 's':
                config.sinker = parse_sinker(optarg);
                break;
            case 'l':
                config.log_level = parse_log_level(optarg);
                break;
            case 't':
                config.threads = parse_threads(optarg);
                break;
            case 'p':
                config.per_thread_file_path = optarg;
                break;
            case 'u':
                config.unite_file_path = optarg;
                break;
            case 'f':
                config.file_mode = optarg;
                break;
            case 'h':
            default:
                print_help();
        }
    }

    return config;
}

level random_level(std::mt19937& rng)
{
    static constexpr level levels[] = {
        level::trace,
        level::debug,
        level::info,
        level::warn,
        level::error,
        level::fatal,
    };
    std::uniform_int_distribution<int> dist(0, 5);
    return levels[dist(rng)];
}

std::string_view random_message(std::mt19937& rng)
{
    static constexpr std::string_view messages[] = {
        "initialized system module",
        "connection lost, retrying",
        "cache invalidated",
        "panic: unexpected state",
        "file not found: config.json",
        "received signal from sensor",
        "task completed successfully"
    };
    std::uniform_int_distribution<int> dist(0, static_cast<int>(std::size(messages)) - 1);
    return messages[dist(rng)];
}

void thread_func(int tid)
{
    std::mt19937 rng(std::random_device {}());

    for (int i = 0; i < 1000000; ++i) {
        level lvl = random_level(rng);
        std::string_view msg = random_message(rng);

        std::this_thread::sleep_for(std::chrono::milliseconds((rng() % 1000) + 750));

        NIO_VLOG(lvl, "{} (thread {})", msg, tid);
    }
}

int main(int argc, char** argv)
{
    Config cfg = parse_arguments(argc, argv);
    if (cfg.sinker.has_value())
        set_direct_sink_fn(cfg.sinker.value());
    if (cfg.log_level)
        set_log_level(cfg.log_level.value());
    if (cfg.per_thread_file_path)
        set_thread_file_path(cfg.per_thread_file_path.value());
    if (cfg.unite_file_path)
        set_unite_file_path(cfg.unite_file_path.value());
    if (cfg.file_mode)
        set_file_mode(cfg.file_mode.value());

    std::vector<std::thread> threads;
    for (std::size_t i = 0; i < cfg.threads; ++i)
        threads.emplace_back(thread_func, i);

    for (auto& t : threads)
        t.join();

    std::this_thread::sleep_for(std::chrono::seconds(10));
}
