#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include "nio/core/string/zstring_view.hpp"

namespace nio::core
{

std::string read_file(
    zstring_view path,
    std::optional<std::size_t> max_bytes = std::nullopt);

}
