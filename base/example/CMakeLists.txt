add_executable(nio-core-example main.cpp)
target_link_libraries(nio-core-example PRIVATE nio-core)
set_target_properties(nio-core-example PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)
