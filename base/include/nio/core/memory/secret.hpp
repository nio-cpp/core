#pragma once

#include <array>
#include <cstddef>
#include <span>

namespace nio::core
{

// Zeroes memory that held a secret, so that the compiler can not drop it
void wipe(std::span<std::byte> secret) noexcept;

/*
Bytes of a secret, zeroed when they go away. An aggregate over std::array: it is used as the array, and a type that
holds it stays an aggregate with no destructor of its own. Every copy is zeroed by itself.
*/
template <std::size_t N>
struct secret_t : std::array<std::byte, N>
{
    ~secret_t()
    {
        wipe(*this);
    }
};

} // namespace nio::core
