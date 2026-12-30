find_package(benchmark REQUIRED)

set(BENCHMARK_SOURCES
    common
    files
    syslog
)

foreach(BENCH ${BENCHMARK_SOURCES})
    add_executable(nio-core-bench-${BENCH} ${BENCH}.cpp)
    target_link_libraries(nio-core-bench-${BENCH} PRIVATE
        benchmark::benchmark
        benchmark::benchmark_main
        nio-core
    )
    set_target_properties(nio-core-bench-${BENCH} PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
    )
endforeach()
