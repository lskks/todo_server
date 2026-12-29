---
title: "ADR 0001: Project Setup and Test Dependency Management"
status: "Accepted"
date: "2026-12-20"
---

# ADR 0001: Project Setup and Test Dependency Management

## Problem

At the start of the project (Lab 0), we need a minimal, reproducible C++17 build and test setup on Linux so we can iterate on `todo_core` with automated unit tests via CTest.

The main decision to make immediately is how to integrate GoogleTest into the CMake build. (We also need to establish baseline choices for language standard, build system, and library linkage.)

## Alternatives

### GoogleTest Integration

1. **CMake `FetchContent`**
   Download a pinned GoogleTest archive during CMake configure and build it as part of the project.
2. **System Package Manager (`find_package(GTest)`)**
   Install GoogleTest on the host (e.g., `apt install libgtest-dev`) and link against the pre-installed package.3. **Git Submodule**
   Vendor the GoogleTest repository directly inside this repo.
4. **Dedicated Package Manager (Conan / vcpkg)**
   Use an external C++ package manager to resolve, build, and cache dependencies.

## Trade-offs

- **`FetchContent`**
  - *Pros*: Reproducible across machines (pinned commit archive), no manual host installation required, zero extra tooling beyond CMake.
  - *Cons*: Requires network access on the first configure, increases initial configure/build time, and does not scale as cleanly once many dependencies exist.
- **System Package Manager**
  - *Pros*: Fast configure, works offline once installed.
  - *Cons*: Version varies across distributions and machines; requires documenting manual setup steps.
- **Git Submodule**
  - *Pros*: Version pinned inside the repo; can work offline after cloning with submodules.
  - *Cons*: Adds submodule management overhead and bloats repository clone workflows.
- **Conan / vcpkg**
  - *Pros*: Strong dependency resolution and caching for larger projects.
  - *Cons*: Heavy setup cost for a project that currently has only one dependency.

## Decision

1. Use **CMake `FetchContent`** with a pinned GoogleTest commit archive, linked via `GTest::gtest_main`, and discovered in CTest via `gtest_discover_tests()`.
2. Keep the baseline project setup minimal: **C++17** (target-scoped via `cxx_std_17`), **CMake 3.20+**, and **`todo_core` as a static library**.

Given that this is a small single-dependency learning project, the reproducibility and low setup friction of `FetchContent` outweigh the one-time network cost during configure.

## Reconsideration

Revisit these decisions when:

- The project adds several third-party dependencies (e.g., SQLite, HTTP/JSON parsing, AI client libraries) — evaluate **Conan**, **vcpkg**, or **system packages**.
- Offline builds or fast clean CI configures become a priority — consider gating tests behind `BUILD_TESTING` (via `include(CTest)`) or caching fetched sources.
- `todo_core` needs to be distributed with a stable binary interface across multiple executables — revisit static vs. shared library linkage.
