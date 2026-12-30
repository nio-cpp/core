#pragma once

#include <cassert>
#if defined(__cpp_lib_unreachable)
#include <utility>
#endif

namespace nio::core
{

#ifdef PVS_STUDIO
#pragma pvs(push)
#pragma pvs(disable : 779)
#endif
// assert(false) in debug builds; reaching it in release is UB
[[noreturn]] inline void unreachable() noexcept
{
    assert(false);
#if defined(__cpp_lib_unreachable)
    std::unreachable();
#elif defined(__GNUC__) || defined(__clang__)
    __builtin_unreachable();
#elif defined(_MSC_VER)
    __assume(false);
#endif
    unreachable();
}

#ifdef PVS_STUDIO
#pragma pvs(pop)
#endif

}
