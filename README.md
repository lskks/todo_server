# TODO Server

## Overview

A C++17 TODO server project on Linux built incrementally through a lab-driven workflow. The long-term goal is a RESTful TODO backend with persistent storage, AI integration, and MCP support.

Current status: **V0.1 / Lab 0 (Project Setup)** — basic build system, static core library, example binary, and unit test setup.

## Project Structure

```text
todo_server/
├── CMakeLists.txt
├── README.md
├── docs/
│   └── adr/
│       └── 0001-project-setup.md
├── examples/
│   └── main.cpp
├── include/
│   └── todo/
│       └── version.h
├── src/
│   └── version.cpp
└── tests/
    └── test.cpp
```

## Dependencies

- Linux environment with a C++17-compatible compiler (GCC / Clang)
- CMake 3.20 or higher
- Git
- GoogleTest (fetched automatically via CMake `FetchContent` on first configure; requires network access)

## Build, Run, and Test

```bash
# Configure and build
cmake -S . -B build
cmake --build build

# Run example
./build/todo_example

# Run tests
ctest --test-dir build --output-on-failure
```
