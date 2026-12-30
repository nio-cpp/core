#pragma once

#include <chrono>
#include <cstddef>
#include <latch>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "consts.hpp"
#include "jthread.hpp"

using namespace std::chrono;

bool wait_until(const std::latch& flag, milliseconds timeout = default_timeout, milliseconds interval = default_interval);

std::vector<std::byte> string_to_bytes(std::string_view str);
std::string bytes_to_string(std::span<const std::byte> bytes);
