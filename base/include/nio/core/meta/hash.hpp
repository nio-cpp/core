#pragma once

#include <cstdint>
#include <functional>

#include <pfr/core.hpp>

#include "nio/core/meta/traits.hpp"

namespace nio
{

template <typename T>
std::size_t hash_value(const T& t)
{
    return std::hash<T> {}(t);
}

// from boost/functional/hash.hpp
template <class T>
inline void hash_combine(std::size_t& seed, const T& t)
{
    auto hash_mix = [](std::uint64_t x) {
        std::uint64_t const m = (std::uint64_t(0xe9846af) << 32) + 0x9b1a615d;

        x ^= x >> 32;
        x *= m;
        x ^= x >> 32;
        x *= m;
        x ^= x >> 28;

        return x;
    };

    seed = hash_mix(seed + 0x9e3779b9 + hash_value(t));
}

}

namespace std
{

template <nio::core::aggregate T>
struct hash<T>
{
    std::size_t operator()(const T& t) const noexcept
    {
        std::size_t seed = 0;
        pfr::for_each_field(t, [&](auto& f) {
            nio::hash_combine(seed, f);
        });
        return seed;
    }
};

}
