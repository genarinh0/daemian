# 0002. Write the daemon in C++20

- **Status:** Accepted
- **Date:** 2026-12-19

## Context

The daemon embeds two inference libraries written in C and C++: llama.cpp for language models and whisper.cpp for speech recognition. Daemian depends on their low-level features: pausing generation between tokens, saving and restoring a sequence's state to free memory, and constraining output with a grammar ([design §5.2](../design.md#52-core-components)).

The daemon also works directly with Linux interfaces that are written in C or exposed as files: sd-bus (systemd's D-Bus library), the Wayland client library, and the cgroup and pressure files under `/sys/fs/cgroup` and `/proc/pressure`.

## Decision

Write the daemon, and the CLI that shares its binary, in C++20, built with CMake. Link llama.cpp and whisper.cpp as libraries and use their APIs directly.

This decision covers the daemon only. The widget is written in QML and the tests and benchmarks in Python ([design §10](../design.md#10-technology-stack)).

## Alternatives considered

- **Rust.** It offers memory safety and a modern toolchain. llama.cpp and whisper.cpp would be reached through community-maintained bindings, which can lag behind the libraries or leave features out. Learning a new language would also compete with building the project.
- **Go.** It offers simple concurrency and is quick to write. Every call into llama.cpp and whisper.cpp would cross into C through cgo, a translation layer that adds a cost to each call and complicates the build.
- **Python.** It is the fastest to write and has mature bindings, such as llama-cpp-python. Those bindings would still stand between Daemian and the low-level features it needs.

## Consequences

- The daemon uses llama.cpp, whisper.cpp and the Linux interfaces through their own APIs, with no binding layer to maintain or wait for.
- C++ is not memory-safe. The project relies on AddressSanitizer, UndefinedBehaviorSanitizer, ThreadSanitizer and clang-tidy to catch errors before they run.
- The build is more involved: CMake, plus building llama.cpp and whisper.cpp as part of the project. How they are included is decided in Phase 1.
- Without a garbage collector, the daemon controls its own memory use, which helps it meet the idle targets in [design §12](../design.md#12-metrics).
