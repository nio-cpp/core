// NOTE: macOS declares memset_s only with this macro, defined before the first include of <string.h>
#define __STDC_WANT_LIB_EXT1__ 1

#include "nio/core/memory/secret.hpp"

#include <cstring>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace nio::core
{

void wipe(std::span<std::byte> secret) noexcept
{
#if defined(_WIN32)
    SecureZeroMemory(secret.data(), secret.size());
#elif defined(__GLIBC__)
    explicit_bzero(secret.data(), secret.size());
#elif defined(__APPLE__)
    memset_s(secret.data(), secret.size(), 0, secret.size());
#else
    // the volatile pointer keeps the compiler from dropping the stores
    volatile std::byte* p = secret.data();
    for (std::size_t i = 0; i < secret.size(); ++i) {
        p[i] = std::byte {};
    }
#endif
}

} // namespace nio::core
