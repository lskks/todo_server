cmake_minimum_required(VERSION 3.20)

project(TodoServer
    VERSION 0.1.0
    LANGUAGES CXX
)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)

enable_testing()

# Core library
add_library(todo_core STATIC
    src/version.cpp
    include/todo/unique_fd.h
    src/unique_fd.cpp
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

add_executable(echoserver
    examples/echoserver.cpp
)

target_link_libraries(todo_example PRIVATE
    todo_core
)

target_link_libraries(echoserver PRIVATE
    todo_core
)

# Test executable
FetchContent_MakeAvailable(googletest)

add_executable(todo_tests
    tests/version_test.cpp
    tests/unique_fd_test.cpp
)

target_link_libraries(todo_tests PRIVATE
    todo_core
    GTest::gtest_main
)

# Enable strict compiler warnings for our own targets only (not GoogleTest)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(todo_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(todo_example PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(todo_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(GoogleTest)
gtest_discover_tests(todo_tests)
