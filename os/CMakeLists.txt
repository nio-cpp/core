# Module os of the core group (nio::core::os)
#   include:   nio/os/
#   namespace: nio::os
# Platform wrappers: os::posix, os::win, os::linux_lib. Platform sources are built only on their own OS.
add_library(nio-os)
add_library(nio::core::os ALIAS nio-os)

target_include_directories(nio-os PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(nio-os PUBLIC nio::core::base)
target_compile_options(nio-os PRIVATE -Wall -Wextra -Werror)
set_target_properties(nio-os PROPERTIES
    OUTPUT_NAME nio-os
    VERSION 1.0.0
    SOVERSION 1
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

if(UNIX)
    target_sources(nio-os PRIVATE src/posix/scoped_fd.cpp src/posix/file.cpp)
endif()
if(CMAKE_SYSTEM_NAME MATCHES "^(Linux|Android)$")
    target_sources(nio-os PRIVATE src/linux/event.cpp)
elseif(WIN32)
    target_sources(nio-os PRIVATE src/win/scoped_handle.cpp src/win/scoped_socket.cpp)
    target_link_libraries(nio-os PUBLIC ws2_32 mswsock advapi32)
endif()

# the tests cover os::posix only
if(NIO_ENABLE_TESTING AND UNIX)
    find_package(GTest REQUIRED)
    add_subdirectory(tests)
endif()

nio_group_component(core os nio-os INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include REQUIRES base)
