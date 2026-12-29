# Daemian

Daemian is not a chatbot. It is a local, offline agent for Arch Linux on [niri](https://github.com/niri-wm/niri) that puts your machine to work while you are away and waits for a natural break before it interrupts you.

> **Status:** early development. The repository builds a placeholder binary and its first unit test, and nothing below is implemented yet. The design is in [`docs/design.md`](docs/design.md), and work is on Phase 1 of its [roadmap](docs/design.md#13-roadmap).

## What it does

- **Works while you are away.** Heavy jobs such as builds, test suites and local model runs start only when you are idle and on AC power. When you come back, they freeze at once and their memory is reclaimed.
- **Protects your attention.** Non-urgent notifications and reminders wait for a natural breakpoint, such as a workspace switch, instead of interrupting you mid-task.
- **Captures tasks by voice.** Hold a key, say what you need to do, and the task is saved together with what you were working on.
- **Acts within clear limits.** Three global modes, Observe, Assist and Act, decide what it may do on its own. Root access and deleting files always ask first, and every decision goes to a tamper-evident, hash-chained audit log.
- **Never touches the network.** Zero network egress, enforced by the operating system. All models run locally on the CPU.

## How it works

A C++ user daemon reads signals from niri, the Wayland idle protocol and the kernel's pressure stall information. A planner decides *when* to act, a local model (llama.cpp and whisper.cpp) proposes *what* to do, and a policy engine decides whether it is allowed. A small Quickshell widget sits on the desktop background and comes to the front when it needs a decision.

The [design document](docs/design.md) covers the architecture, the permission model, the target platform and the roadmap.

## Building

Daemian needs CMake 3.21 or newer, Ninja and a C++20 compiler. On Arch Linux:

```console
$ sudo pacman -S --needed cmake ninja gcc
```

Configure, build and run the tests with the `debug` preset:

```console
$ cmake --preset debug
$ cmake --build --preset debug
$ ctest --preset debug
```

The first configure downloads GoogleTest. The binary is written to `build/build-debug/src/daemian/daemian`. A `release` preset is also available.

## Scope

Daemian is built for one user, one machine and one compositor: Arch Linux on niri, on a laptop without a discrete GPU. It is not packaged for other systems.

## License

[MIT](LICENSE)
