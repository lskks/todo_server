cmake_minimum_required(VERSION 3.20)

project(TodoServer
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)

enable_testing()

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

# Test executable
add_executable(todo_tests
    tests/test.cpp
)

FetchContent_MakeAvailable(googletest)

target_link_libraries(todo_example PRIVATE
    todo_core
)

target_link_libraries(todo_tests PRIVATE
    todo_core
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(todo_tests)