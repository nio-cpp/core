<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/nio-cpp/logo/main/svg/nio-logo-dark-transparent.svg">
    <img alt="nio" src="https://raw.githubusercontent.com/nio-cpp/logo/main/svg/nio-logo-light-transparent.svg" height="88">
  </picture>
</p>

<h3 align="center">nio-core</h3>

<p align="center">Logging, OS wrappers and command line parsing</p>

<p align="center">
  <img alt="C++23" src="https://img.shields.io/badge/C%2B%2B-23-A3A3A3">
  <img alt="Linux, macOS, Windows" src="https://img.shields.io/badge/Linux%20%7C%20macOS%20%7C%20Windows-22C55E">
  <img alt="MIT or Apache 2.0" src="https://img.shields.io/badge/license-MIT%20%7C%20Apache--2.0-FBBF24">
</p>

<!-- shared:usage -->

## Usage

```cpp
#include <nio/core/ip/ipv4_subnet.hpp>
#include <nio/core/log.hpp>

#include <cstdio>
#include <unistd.h>

int main()
{
    nio::core::ipv4 address("192.168.1.100");
    NIO_LOG_INFO("listening on {}, pid {}", address, ::getpid());
}
```

<!-- /shared -->

## Get it

Requirements:

- CMake 3.24+
- [CPM.cmake](https://github.com/cpm-cmake/CPM.cmake) 0.40+

```cmake
CPMAddPackage("gh:nio-cpp/core#main")
target_link_libraries(app PRIVATE nio::core::base)
```

Dependencies, downloaded at configure time:

| Dependency | Used for |
|---|---|
| [AnyAny](https://github.com/kelbon/AnyAny) | type erasure |
| [pfr_non_boost](https://github.com/apolukhin/pfr_non_boost) | reflection of aggregates |
| [clinok](https://github.com/kelbon/clinok) | command line options of `nio::core::cli` |

To list a dependency explicitly, put it before the libraries which depend on it.

If you prefer to manage the dependencies yourself, set `NIO_FETCH_DEPENDENCIES=OFF`: nothing is downloaded,
and the library looks for them with `find_package()`.
See the [own-dependencies](https://github.com/nio-cpp/examples/tree/main/own-dependencies) example.

More examples are in [nio-cpp/examples](https://github.com/nio-cpp/examples).

<!-- shared:components -->

## Components

| Component | Target | Headers | Namespace | What it is |
|---|---|---|---|---|
| `base` | `nio::core::base` | `nio/core/` | `nio::core`, `nio::core::log` | logger, errors, IP addresses, encodings, strings, secrets |
| `os` | `nio::core::os` | `nio/os/` | `nio::os::posix`, `::win`, `::linux_lib` | scoped handles, files, events |
| `cli` | `nio::core::cli` | `nio/core/cli/` | `nio::core::cli` | command line parsing on [clinok](https://github.com/kelbon/clinok) |

<!-- /shared -->

<!-- shared:options -->

## Options

| Option | Own build | As a dependency | What it controls |
|---|---|---|---|
| `NIO_ENABLE_TESTING` | ON | OFF | tests |
| `NIO_ENABLE_BENCHS` | ON | OFF | benchmarks |
| `NIO_ENABLE_EXAMPLES` | ON | OFF | examples |
| `NIO_ENABLE_INSTALL` | ON | OFF | install rules |
| `NIO_LOG_MIN_LEVEL` | `auto` | `auto` | `trace` … `fatal`, `_off`; lower levels are compiled out, `auto` follows the build type |
| `NIO_LOG_WITH_SOURCE` | by build type | by build type | file and line in the log; ON for Debug and RelWithDebInfo |
| `NIO_LOG_MAP_SOURCE_PREFIX` | ON | ON | shorten those paths to start from the library name |
| `NIO_SANITIZE` | OFF | OFF | `ADDRESS` (with LSan and UBSan) or `THREAD` (with UBSan) |

<!-- /shared -->

## Development

```sh
cmake --preset debug-linux      # debug-macos, debug-windows
cmake --build build
ctest --test-dir build
```

<!-- shared:formatting -->

## Formatting

The code is formatted with `clang-format` of the major version pinned in `cmake/clang-format-version.cmake`.

```sh
cmake -S . -B build
cmake --build build --target format-check       # prints what differs
cmake --build build --target format             # reformats
cmake -DMODE=check -P cmake/format-run.cmake    # without configuring the project; -DMODE=format reformats
```

`clang-format-<version>` (or `clang-format` of that major version) is taken from `PATH`. Another path: `-DNIO_CLANG_FORMAT=<path>`, any version: `-DNIO_FORMAT_USE_SYSTEM=ON`.

<!-- /shared -->

### Installing clang-format

Static binaries of the pinned version for Linux, macOS and Windows: [clang-format-static](https://github.com/nio-cpp/clang-format-static/blob/main/docs/install.md).
