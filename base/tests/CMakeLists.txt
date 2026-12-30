include(GoogleTest)

add_executable(nio-core-tests
    ${CMAKE_CURRENT_SOURCE_DIR}/crypto/test_base64.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ranges/test_span_split.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/test_buffer_utils.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_constexpr_string.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_env.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_bytes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_formatters.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_guarded.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_intrusive_ref_counter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_host.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_ipv4.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_ipv6.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_name_type.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_oneof.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_pfr_extension.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_read_file.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_secret.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_sha1.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_required_optional.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_zstring_view.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
)
target_compile_options(nio-core-tests PRIVATE -Wall -Wextra -Werror)
if(WIN32)
    # -Wno-maybe-uninitialized is GCC only, clang rejects it under -Werror
    target_compile_options(nio-core-tests PRIVATE $<$<CXX_COMPILER_ID:GNU>:-Wno-maybe-uninitialized>) # mingw: a million false positives
    target_link_options(nio-core-tests PRIVATE -static)
endif()
target_include_directories(nio-core-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(nio-core-tests PUBLIC nio-core GTest::gtest)
set_target_properties(nio-core-tests PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME nio-core-tests COMMAND nio-core-tests)
set_tests_properties(nio-core-tests PROPERTIES TIMEOUT 300)

add_subdirectory(log)
