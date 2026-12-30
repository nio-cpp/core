cmake_minimum_required(VERSION 3.24)

# Group modules are built in one project and find each other by target name. The provider (cmake/group-provider.cmake)
# is needed only for find_package() of modules inside the group. Two modes:
#  - the group is the build root: the provider comes from cmake/group-provider.cmake; it can only be set
#    from CMAKE_PROJECT_TOP_LEVEL_INCLUDES of the first project();
#  - the group is added by the consumer as a subdirectory: the provider and nio_group_provide() come from the consumer.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_LIST_DIR)
    list(APPEND CMAKE_PROJECT_TOP_LEVEL_INCLUDES ${CMAKE_CURRENT_LIST_DIR}/cmake/group-provider.cmake)
endif()

project(nio-core
    DESCRIPTION "Nio core libraries"
    LANGUAGES CXX
)

option(NIO_ENABLE_TESTING "Set to ON to enable building of tests" ${PROJECT_IS_TOP_LEVEL})
option(NIO_ENABLE_INSTALL "Set to ON to enable gnu install" ${PROJECT_IS_TOP_LEVEL})
option(NIO_ENABLE_BENCHS "Set to ON to enable building benchs" ${PROJECT_IS_TOP_LEVEL})
option(NIO_ENABLE_EXAMPLES "Set to ON to enable building examples" ${PROJECT_IS_TOP_LEVEL})

# Order: a module goes after those it depends on (base <- os <- cli)
set(NIO_CORE_MODULES base os cli)

if(PROJECT_IS_TOP_LEVEL)
    include(cmake/format.cmake)
endif()
include(cmake/nio-group.cmake)

# Module tests are registered in their directories; so that ctest from the build root sees all of them, include them here
enable_testing()

if(NOT COMMAND nio_group_provide)
    message(FATAL_ERROR "The function nio_group_provide() is not defined: when the group is added as a subdirectory, the dependency provider of the consumer has to define it")
endif()

foreach(module IN LISTS NIO_CORE_MODULES)
    add_subdirectory(${module})
endforeach()

nio_group_install_package(core)

# Group aggregate when built from source: nio::core links everything built (components nio::core::base, ::os, ::cli)
add_library(nio-core-all INTERFACE)
add_library(nio::core ALIAS nio-core-all)
foreach(module IN LISTS NIO_CORE_MODULES)
    target_link_libraries(nio-core-all INTERFACE nio::core::${module})
endforeach()
