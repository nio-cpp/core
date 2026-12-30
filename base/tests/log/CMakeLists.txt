add_executable(nio-core-log-tests
    ${CMAKE_CURRENT_SOURCE_DIR}/test_level.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_logger.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_logger_multi_tu.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_logger_ref.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_logger_ref_tagged_tu.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_logger_tag_a.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_logger_tag_b.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_logger_tag_redefine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/test_timestamp.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
)
target_include_directories(nio-core-log-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)
target_link_libraries(nio-core-log-tests PUBLIC nio-core GTest::gtest)
if(WIN32)
    target_link_options(nio-core-log-tests PRIVATE -static)
endif()
if(NIO_LOG_HAS_STD_CHRONO_TZ)
    target_compile_definitions(nio-core-log-tests PRIVATE NIO_LOG_HAS_STD_CHRONO_TZ)
endif()
set_target_properties(nio-core-log-tests PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)
add_test(NAME nio-core-log-tests COMMAND nio-core-log-tests)
set_tests_properties(nio-core-log-tests PROPERTIES TIMEOUT 300)
