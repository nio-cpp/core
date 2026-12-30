# Module core of the core group (nio::core::base)
#   include:   nio/core/
#   namespace: nio::core
# Platform-independent core: log, ip, base64, env, etc.
include(CheckCXXSourceCompiles)
include(CMakePushCheckState)

include(${CMAKE_CURRENT_LIST_DIR}/cmake/sanitize.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/log-defs.cmake)

find_package(anyany REQUIRED)
find_package(pfr-non-boost REQUIRED)

# std::chrono time zone API is needed by log for local time
cmake_push_check_state(RESET)
set(CMAKE_REQUIRED_FLAGS "${CMAKE_CXX20_STANDARD_COMPILE_OPTION}")
check_cxx_source_compiles([=[
#include <chrono>

int main()
{
    const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    const auto* zone = std::chrono::current_zone();
    const auto info = zone->get_info(now);
    (void)info.offset;
    return 0;
}
]=] NIO_LOG_HAS_STD_CHRONO_TZ)
cmake_pop_check_state()
message(STATUS "[nio-core] NIO_LOG_HAS_STD_CHRONO_TZ: ${NIO_LOG_HAS_STD_CHRONO_TZ}")
if(NOT NIO_LOG_HAS_STD_CHRONO_TZ AND NOT UNIX)
    message(FATAL_ERROR "[nio-core] std::chrono timezone API is unavailable and no fallback is implemented for this platform")
endif()

add_library(nio-core
    src/env.cpp
    src/read_file.cpp
    src/secret.cpp

    src/ip/ipv4.cpp
    src/ip/ipv4_subnet.cpp
    src/ip/ipv6.cpp

    src/log/backend.cpp
    src/log/common.cpp
    src/log/config.cpp
    src/log/scoped_file.cpp
    src/timestamp.cpp
)
add_library(nio::core::base ALIAS nio-core)

target_include_directories(nio-core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(nio-core PUBLIC anyany::anyanylib pfr::pfr-non-boost)
target_compile_options(nio-core PRIVATE -Wall -Wextra -Werror)
# The CRT headers of Windows mark getenv, fopen and the like as deprecated, which -Werror turns into errors
if(WIN32)
    target_compile_definitions(nio-core PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
set_target_properties(nio-core PROPERTIES
    OUTPUT_NAME nio-core
    VERSION 1.0.0
    SOVERSION 1
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
if(NIO_LOG_HAS_STD_CHRONO_TZ)
    target_compile_definitions(nio-core PRIVATE NIO_LOG_HAS_STD_CHRONO_TZ)
endif()

nio_log_apply(nio-core BUILD_ONLY)

nio_group_component(core base nio-core INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include
    DEPENDS anyany pfr-non-boost
    POST_INCLUDE ${CMAKE_CURRENT_SOURCE_DIR}/cmake/post-core.cmake)
if(NIO_ENABLE_INSTALL)
    install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/cmake/log-defs.cmake DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nio-core RENAME nio-core-log-defs.cmake)
endif()

if(NIO_ENABLE_BENCHS)
    add_subdirectory(benchs) # only build
endif()
if(NIO_ENABLE_EXAMPLES)
    add_subdirectory(example) # only build
endif()
if(NIO_ENABLE_TESTING)
    find_package(GTest REQUIRED)
    add_subdirectory(tests)
endif()
