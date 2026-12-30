#pragma once

#include <cstddef>
#include <limits>
#include <span>
#include <string_view>

#include <nio/core/string/zstring_view.hpp>
#include <nio/os/posix/scoped_fd.hpp>

namespace nio::os::posix
{

// An unnamed file in `dir` (O_TMPFILE); where that is not supported, a file from mkostemp() with `prefix`, unlinked at once
scoped_fd make_temp_file(core::zstring_view dir, std::string_view prefix = "nio-tmp");

// Writes all of `data` to `fd` in pieces of at most `max_chunk` bytes, retries on EINTR, throws core::error on failure
void write_all(int fd, std::span<const std::byte> data, std::size_t max_chunk = std::numeric_limits<std::size_t>::max());

} // namespace nio::os::posix
