# 0006. Use GoogleTest for unit tests

- **Status:** Accepted
- **Date:** 2026-12-26

## Context

The daemon's logic is unit-tested in C++: the policy engine for every action in every mode, the audit hash chain, protocol parsing and the planner's state machine ([design §11](../design.md#11-testing-and-validation)). Several of those components talk to the system through interfaces that tests replace with fakes, such as the sensors and the executor.

The design document left the choice of unit-test library open. The first build of the project needs one, because the tests are built and run by CMake and by CI from the first commit that contains code.

## Decision

Use GoogleTest for C++ unit tests.

- CMake downloads it with `FetchContent`, pinned to a release tag, so the laptop and CI build the same version.
- Tests are registered with CTest through `gtest_discover_tests`, so `ctest` lists and runs each test case separately.
- Test executables link `GTest::gtest_main` and the `daemian_core` library, which holds the daemon's logic. The `daemian` executable contains only `main.cpp`.

This decision covers unit tests only. Integration tests and benchmarks are written in Python with pytest ([design §10](../design.md#10-technology-stack)).

## Alternatives considered

- **Catch2.** Its assertions read as plain C++ expressions, and its sections make shared setup easy to write. It has no mocking library of its own, so faking the sensors and the executor would need a second dependency.
- **doctest.** It is a single header and the fastest of the three to compile. It has fewer features and also has no mocking library.
- **The system's GoogleTest package.** Arch packages it as `gtest`, which would avoid the download. The version would then depend on the machine, and CI's Ubuntu runner ships a different one.

## Consequences

- GoogleMock comes with GoogleTest, so interfaces can be mocked without another dependency.
- The first configure of a fresh build directory needs network access to download GoogleTest. The no-network rule of [ADR 0003](0003-allow-no-network-access.md) is about the daemon at run time and is not affected.
- GoogleTest is compiled as part of the project, which adds to the first build of each build directory.
- Upgrading GoogleTest is a one-line change to the pinned tag, reviewed through a pull request.
