#pragma once

#include <cassert>
#include <cstddef>
#include <utility>

#include "nio/core/unreachable.hpp"

namespace nio::core
{

// cb.template operator()<I>() for each I in [0, N)
template <size_t N>
constexpr void for_each_index(auto&& cb)
{
    [&]<size_t... I>(std::index_sequence<I...>) {
        (cb.template operator()<I>(), ...);
    }(std::make_index_sequence<N> {});
}

// cb.template operator()<0, 1, ..., N - 1>()
template <size_t N>
constexpr decltype(auto) call_on_indexes(auto&& cb)
{
    return [&]<size_t... I>(std::index_sequence<I...>) {
        return cb.template operator()<I...>();
    }(std::make_index_sequence<N> {});
}

constexpr std::size_t VISIT_INDEX_MAX = 1024 - 1;

// f.template operator()<i>() for a run-time `i`, through a switch that compilers turn into a jump table
// Precondition: i <= Max
template <size_t Max>
constexpr decltype(auto) visit_index(auto&& f, size_t i)
{
    static_assert(Max <= VISIT_INDEX_MAX);
    assert(i <= VISIT_INDEX_MAX);
    switch (i) {
#define NIO_SWITCH_CASE(INDEX)                     \
    case INDEX: {                                  \
        if constexpr (INDEX <= Max) {              \
            return f.template operator()<INDEX>(); \
        } else {                                   \
            unreachable();                         \
        }                                          \
    }
#define NIO_SWITCH_CASE4(I) \
    NIO_SWITCH_CASE(I)      \
    NIO_SWITCH_CASE(I + 1)  \
    NIO_SWITCH_CASE(I + 2)  \
    NIO_SWITCH_CASE(I + 3)
#define NIO_SWITCH_CASE8(I) NIO_SWITCH_CASE4(I) NIO_SWITCH_CASE4(I + 4)
#define NIO_SWITCH_CASE16(I) NIO_SWITCH_CASE8(I) NIO_SWITCH_CASE8(I + 8)
#define NIO_SWITCH_CASE32(I) NIO_SWITCH_CASE16(I) NIO_SWITCH_CASE16(I + 16)
#define NIO_SWITCH_CASE64(I) NIO_SWITCH_CASE32(I) NIO_SWITCH_CASE32(I + 32)
#define NIO_SWITCH_CASE128(I) NIO_SWITCH_CASE64(I) NIO_SWITCH_CASE64(I + 64)
#define NIO_SWITCH_CASE256(I) NIO_SWITCH_CASE128(I) NIO_SWITCH_CASE128(I + 128)
#define NIO_SWITCH_CASE512(I) NIO_SWITCH_CASE256(I) NIO_SWITCH_CASE256(I + 256)
#define NIO_SWITCH_CASE1024(I) NIO_SWITCH_CASE512(I) NIO_SWITCH_CASE512(I + 512)
        NIO_SWITCH_CASE1024(0);
    }
    unreachable();
#undef NIO_SWITCH_CASE
#undef NIO_SWITCH_CASE4
#undef NIO_SWITCH_CASE8
#undef NIO_SWITCH_CASE16
#undef NIO_SWITCH_CASE32
#undef NIO_SWITCH_CASE64
#undef NIO_SWITCH_CASE128
#undef NIO_SWITCH_CASE256
#undef NIO_SWITCH_CASE512
#undef NIO_SWITCH_CASE1024
}

}
