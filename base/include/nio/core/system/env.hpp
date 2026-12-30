#pragma once

#include <optional>
#include <string>

#include "nio/core/string/zstring_view.hpp"

namespace nio::core
{

// nullopt if the variable is not set or empty
std::optional<std::string> find_env(core::zstring_view name);

// Throws if the variable is not set or empty
std::string get_env(core::zstring_view name);

std::string read_file_from_env(core::zstring_view name, std::optional<std::size_t> max_bytes = std::nullopt);

// The file name of the executable without the directory and ".exe", empty if the OS does not give it
std::string process_name();

}
