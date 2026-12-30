add_executable(nio-os-tests
    test_file.cpp
    ${CMAKE_CURRENT_LIST_DIR}/../../base/tests/main.cpp
)
target_link_libraries(nio-os-tests PUBLIC nio-os GTest::gtest)
set_target_properties(nio-os-tests PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
add_test(NAME nio-os-tests COMMAND nio-os-tests)
set_tests_properties(nio-os-tests PROPERTIES TIMEOUT 300)
