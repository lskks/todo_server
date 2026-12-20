cmake_minimum_required(VERSION 3.20)

project(TodoServer
    VERSION 0.1.0
    LANGUAGES CXX
)

# Core library
add_library(todo_core STATIC
    src/version.cpp
)

target_include_directories(todo_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(todo_core PUBLIC
    cxx_std_17
)

# Example executable
add_executable(todo_example
    examples/main.cpp
)

target_link_libraries(todo_example PRIVATE
    todo_core
)