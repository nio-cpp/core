#include "nio/core/system/read_file.hpp"

#include <array>
#include <filesystem>
#include <fstream>

namespace nio::core
{

/*
Reads to the end of the file, not to the size it reports: a file of /proc or /sys reports 0, and a growing file has
more by the time it is read. The size only reserves the string
*/
std::string read_file(
    zstring_view path,
    std::optional<std::size_t> max_bytes)
{
    std::ifstream file(path.data(), std::ios::binary);
    if (!file.is_open()) {
        const auto ec = std::error_code(errno, std::generic_category());
        throw core::error("failed to open '{}': {}", path, ec.message());
    }

    std::string result;
    std::error_code fs_ec;
    const auto size_hint = std::filesystem::file_size(path.data(), fs_ec);
    if (!fs_ec && size_hint <= max_bytes.value_or(result.max_size())) {
        result.reserve(static_cast<std::size_t>(size_hint));
    }

    std::array<char, 64 * 1024> chunk;
    while (file) {
        file.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
        result.append(chunk.data(), static_cast<std::size_t>(file.gcount()));
        if (max_bytes.has_value() && result.size() > *max_bytes) {
            throw core::error("file '{}' exceeds limit of {} bytes", path, *max_bytes);
        }
    }

    if (file.bad()) {
        throw core::error("failed to read '{}': I/O error", path);
    }

    return result;
}

}
