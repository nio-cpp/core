# Module cli of the core group (nio::core::cli)
#   include:   nio/core/cli.hpp, nio/core/cli/
#   namespace: nio::core::cli
# Command-line argument parsing on clinok. Header-only.
find_package(clinok REQUIRED)

add_library(nio-cli INTERFACE)
add_library(nio::core::cli ALIAS nio-cli)
target_include_directories(nio-cli INTERFACE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(nio-cli INTERFACE nio::core::base clinok::clinoklib)
target_compile_features(nio-cli INTERFACE cxx_std_23)

nio_group_component(core cli nio-cli INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include REQUIRES base DEPENDS clinok)

if(NIO_ENABLE_TESTING)
    find_package(GTest REQUIRED)
    add_subdirectory(tests)
endif()
