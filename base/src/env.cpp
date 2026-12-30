#include "nio/core/system/env.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(__ANDROID__) || defined(__APPLE__) || defined(__FreeBSD__)
#include <stdlib.h>
#elif defined(__linux__)
extern "C" char* program_invocation_short_name;
#endif

#include <cstdlib>
#include <utility>

#include "nio/core/system/read_file.hpp"

namespace nio::core
{

std::optional<std::string> find_env(core::zstring_view name)
{
    const char* env = std::getenv(name.data());
    if (!env || !*env)
        return std::nullopt;
    return env;
}

std::string get_env(core::zstring_view name)
{
    std::optional<std::string> env = find_env(name);
    if (!env)
        throw core::error("Environment variable `{}` is not set or empty", name);
    return std::move(*env);
}

std::string read_file_from_env(core::zstring_view name, std::optional<std::size_t> max_bytes)
{
    return read_file(get_env(name), max_bytes);
}

std::string process_name()
{
#ifdef _WIN32
    char path[MAX_PATH];
    const DWORD size = ::GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string_view name(path, size);
    name.remove_prefix(name.find_last_of("\\/") + 1);
    if (name.ends_with(".exe"))
        name.remove_suffix(4);
    return std::string(name);
#elif defined(__ANDROID__) || defined(__APPLE__) || defined(__FreeBSD__)
    const char* name = ::getprogname();
    return name ? name : "";
#elif defined(__linux__)
    return program_invocation_short_name ? program_invocation_short_name : "";
#else
    return {};
#endif
}

}
