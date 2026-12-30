# The direct dependencies of this repository, their sources and versions are in nio-cpp/cmake.

nio_require(anyany pfr_non_boost clinok)

if(NIO_ENABLE_BENCHS)
    nio_require(benchmark)
endif()

if(NIO_ENABLE_TESTING)
    nio_require(googletest)
endif()
