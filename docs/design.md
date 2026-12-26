# Daemian: Design Document

| | |
|---|---|
| **Status** | Draft |
| **Author** | Genaro Mercado ([@genarinh0](https://github.com/genarinh0)) |
| **Last updated** | 2026-12-26 |

## Contents

1. [Summary](#1-summary)
2. [Goals and non-goals](#2-goals-and-non-goals)
3. [Motivation](#3-motivation)
4. [User experience](#4-user-experience)
5. [Architecture](#5-architecture)
6. [Permission model](#6-permission-model)
7. [Modules](#7-modules)
8. [Resource budget](#8-resource-budget)
9. [Platform](#9-platform)
10. [Technology stack](#10-technology-stack)
11. [Testing and validation](#11-testing-and-validation)
12. [Metrics](#12-metrics)
13. [Roadmap](#13-roadmap)
14. [Risks and open questions](#14-risks-and-open-questions)
15. [Glossary](#glossary) and [References](#references)

---

## 1. Summary

Daemian is a local, offline agent for Arch Linux. It runs as a user daemon and has a small widget on the desktop.

It watches how the machine is used: which window has focus, whether you are at the keyboard, and how much pressure the CPU and memory are under. It uses that to decide **when** to act:

- Heavy work runs while you are away and pauses the moment you come back.
- Notifications and reminders wait for a natural break instead of interrupting you in the middle of a task.

Everything Daemian may do is governed by one of three global modes: **Observe**, **Assist** and **Act**. Every decision is recorded in a tamper-evident audit log, and the daemon never touches the network.

Daemian is not a chatbot and has no chat window. You interact with it through a glanceable widget, push-to-talk and a minimal launcher.

## 2. Goals and non-goals

### Goals

| # | Goal |
|---|---|
| G1 | **Use the machine when you don't.** Background work runs only while you are away and gives the machine back within a bounded latency when you return. |
| G2 | **Protect attention.** Non-urgent interruptions are deferred to natural breakpoints. |
| G3 | **Capture tasks with low friction.** Push-to-talk turns a spoken thought into a task with its context attached. |
| G4 | **Least privilege, visible to the user.** Three global modes, fixed rules no mode can override, an audit log, and boundaries enforced by the operating system. |
| G5 | **Local and offline.** No network access; all models run on the CPU. |
| G6 | **Light enough for a laptop.** Under 1 GB of RAM while you are using the machine (target). |
| G7 | **Measurable.** Every claim in this document is backed by a test or a benchmark. |

### Non-goals (for now)

- **A chatbot or conversational assistant.**
- **A coding agent.** Tasks meant for a coding assistant are prepared as hand-offs that the user runs; Daemian does not write code.
- **Network access of any kind,** including system updates, web search and cloud models.
- **Packaging for other users.** The project targets one user, one machine and one compositor (niri). Other compositors are out of scope.
- **A wake word or always-on listening.**
- **Replacing system-level OOM handling.** `systemd-oomd` remains the last line of defense ([§9](#9-platform)).

## 3. Motivation

A personal machine has two scarce resources, **compute** and **attention**. Today's tools manage neither with any awareness of the person using it.

Daemian grew out of two experiences: building TrustNode, which showed the cost of compute, and day-to-day work as a developer, which showed the cost of attention.

**Compute.** Local workloads compete with interactive work on a laptop without a GPU: LLM inference, document audits, builds, test suites, containers. TrustNode is a local RAG compliance auditor with zero network egress, and its Llama 3.1 audits ran on a borrowed machine. On a 16 GB laptop without a GPU, the same audits would have to share the machine with everything else: either the audit waits, or the user does. That expectation is still to be measured on the target laptop ([§13](#13-roadmap), Phase 2).

The plan is to give a local model heavy work of many kinds: audits for TrustNode, jobs for other projects, and personal tasks. That work should back off while the machine is in use and run at full speed while it is not. Work done while the laptop sits unused costs the user nothing.

**Attention.** Notifications arrive whenever they arrive, and to-do items end up scattered across a daily notepad. Some of those items are work tasks meant for an AI coding assistant, but they only get done if someone remembers them at the right moment. Research on interruption timing shows that *when* an interruption arrives matters. In the Oasis study, deferring notifications to breakpoints between tasks reduced frustration and the time needed to resume work [[1]](#references).

**What exists covers only pieces of the problem:**

| Tool | What it does | What it lacks |
|---|---|---|
| ActivityWatch | Tracks activity | Takes no action |
| runwhenidle | Pauses one command while you are active | The command keeps its memory |
| earlyoom, systemd-oomd | Kill processes in an emergency | Act only in emergencies, by killing |
| ananicy-cpp, system76-scheduler | Apply static priority rules | Rules are static |
| mako, dunst, swaync | Show notifications | Show everything immediately |

None of them combines *user state* with *machine state* to make decisions. None makes its own actions auditable.

**Thesis.** One daemon that knows both what you are doing and what the machine is doing can make better decisions than a set of separate tools. That only holds if its power is explicitly bounded and easy to inspect.

## 4. User experience

### 4.1 A day with Daemian

- **09:10.** You hold the push-to-talk key and say *"revisar el PR de Ana después del standup"* ("review Ana's PR after standup"). The task lands in the hub as a reminder. It appears at your first breakpoint after 10:00.
- **11:30.** A burst of chat notifications arrives while you are focused in the editor. Daemian holds them and delivers a one-line digest when you switch workspaces.
- **13:00.** You leave for lunch. After a few idle minutes, and with the laptop on AC power, the queued document audit starts.
- **13:45.** You come back. The audit freezes immediately and its memory is reclaimed. The widget shows a short *"While you were away"* report.

### 4.2 The widget

A rounded square on the desktop, in the spirit of a clock or media widget. It lives in niri's backdrop layer, so you see it on empty workspaces and in the overview. It comes to the front only in three situations:

- a decision needs you;
- you press its hotkey;
- push-to-talk is active.

| State | What it shows |
|---|---|
| Idle | Current mode and one status line, e.g. *"2 jobs queued · 1 reminder for your next break"* |
| Decision | One question at a time, with buttons. If unanswered, it times out to the safe default: deny. |
| Listening | Live transcription while push-to-talk is held |
| Report | *"While you were away"*: jobs completed, notifications held, memory recovered |

It never shows more than one question at a time and never shows a conversation transcript.

### 4.3 Push-to-talk and launcher

**Push-to-talk.** Hold a key (a niri binding), speak, release. Speech is transcribed locally. It is expected to be Spanish, with English technical terms mixed in. Daemian listens only while the key is held.

**Launcher.** A minimal prompt, similar to rofi, accepts the same input typed.

### 4.4 Modes

You switch between **Observe**, **Assist** and **Act** from the widget or the CLI, and the current mode is always visible. See [§6](#6-permission-model).

### 4.5 Command line

```console
$ daemian status            # mode, user state, machine state, queued work
$ daemian mode assist       # switch mode
$ daemian jobs              # list background jobs
$ daemian audit tail        # recent decisions
$ daemian audit verify      # check the audit log's hash chain
```

## 5. Architecture

```mermaid
flowchart TB
    subgraph desktop ["Desktop"]
        widget["Widget<br/>Quickshell · QML"]
        cli["daemian CLI"]
    end

    subgraph daemon ["daemian · C++ user daemon"]
        sensors["Sensors"]
        planner["Planner"]
        modules["Modules"]
        brain["Brain<br/>llama.cpp · whisper.cpp"]
        policy["Policy engine"]
        executor["Executor"]
        audit[("Audit log")]
    end

    subgraph linux ["Linux"]
        niri["niri IPC"]
        idle["ext-idle-notify"]
        psi["PSI"]
        cg["cgroups v2 · systemd"]
        dbus["D-Bus"]
    end

    helper["daemian-helper<br/>root, via polkit"]

    widget <-->|"JSON lines · Unix socket"| daemon
    cli <-->|"JSON lines · Unix socket"| daemon
    niri & idle & psi --> sensors
    sensors --> planner --> modules
    modules <--> brain
    modules -->|"proposed action"| policy
    policy -->|"ask"| widget
    policy -->|"allowed"| executor
    policy --> audit
    executor --> cg
    executor --> dbus
    executor -->|"allow-listed commands"| helper
```

### 5.1 Processes

| Process | Runs as | Role |
|---|---|---|
| `daemian` | User, as the systemd user unit `daemian.service`, started with niri's graphical session | The daemon. The same binary is also the CLI client. |
| Widget | User, as a Quickshell configuration | Shows state and asks questions. It holds no logic of its own. |
| `daemian-helper` | Root, launched through polkit, one command per launch | Runs a fixed list of privileged commands. It never stays running. |

### 5.2 Core components

**Sensors** turn system signals into two streams: *user state* and *machine state*. The signals are:

- **niri IPC event stream:** focused window, workspace changes, windows opened and closed [[4]](#references).
- **`ext-idle-notify-v1`:** the Wayland events for "idle" and "resumed" [[3]](#references).
- **Pressure Stall Information (PSI):** CPU, memory and I/O pressure, system-wide and per cgroup [[2]](#references).
- **UPower over D-Bus:** whether the laptop is on AC power or battery.
- **Optional git hooks:** commits reported as breakpoints, via `daemian event commit`.

**Planner** derives the states below and decides *when* things happen: when jobs may run, when notifications are delivered, when a question is worth asking. Questions are batched for breakpoints.

| User state | Meaning |
|---|---|
| Active | You are using the machine |
| Breakpoint | A short window after a natural task boundary |
| Away | You have been idle for longer than a threshold |

| Machine state | Meaning |
|---|---|
| Calm | Resources are available |
| Pressured | PSI shows contention |
| On battery | No heavy work is started |

**Brain** links llama.cpp as a library. It has two model roles:

- a small **router** model for classification and short decisions;
- a larger **worker** model for summaries and diagnosis, loaded only while you are away.

Speech recognition uses whisper.cpp. Model output is constrained by a grammar, so it always parses into a typed *proposal*; the model never executes anything itself. Model files are provided by the user, and Daemian never downloads them.

**Policy engine.** Every action is a typed request: its kind, its target, whether it is reversible and whether it needs root. The engine evaluates it against the current mode and the fixed rules and returns **allow**, **ask** or **deny**. Every decision is logged.

**Executor** runs approved actions:

- Jobs start as transient systemd user units inside a dedicated slice, `daemian-jobs.slice`, at idle CPU weight and without network access ([§6.5](#65-enforcement-by-the-operating-system)).
- Jobs and apps are frozen and thawed through `cgroup.freeze`. Memory is pushed out through `memory.reclaim`.
- Inference pauses between tokens and can save its sequence state, which frees its memory.

**Audit log.** An append-only, hash-chained JSON Lines file. See [§6.4](#64-audit-log).

**IPC.** Newline-delimited JSON over a Unix socket at `$XDG_RUNTIME_DIR/daemian/daemian.sock`, mode `0600`. Every message carries a protocol version, for example `{"v":1,"type":"state",…}`.

### 5.3 Modules

Each module declares three things:

- the events it subscribes to;
- the action kinds it may *propose*;
- the permissions it needs.

Modules never call the executor directly. Everything they want done goes through the policy engine.

```cpp
// Illustrative only; the real interface is decided in Phase 1.
class Module {
public:
    virtual ~Module() = default;
    virtual std::string_view name() const = 0;
    virtual std::span<const ActionKind> proposes() const = 0;
    virtual void on_event(const Event& event, Proposals& out) = 0;
};
```

### 5.4 Files

Daemian follows the XDG base directory conventions.

| What | Where |
|---|---|
| Configuration | `~/.config/daemian/config.toml` |
| Audit log and state | `~/.local/state/daemian/` |
| Models | `~/.local/share/daemian/models/` |
| Socket | `$XDG_RUNTIME_DIR/daemian/` |

## 6. Permission model

### Principles

1. **The model proposes; the policy engine decides.** No path leads from model output to execution without passing through policy.
2. **Reversible first.** Freeze before terminating. Snapshot before modifying. Commit a config to git before editing it.
3. **Least privilege by default.** A fresh install starts in Observe.
4. **Enforced by the operating system wherever possible,** not by promises.

### 6.1 Modes

| Mode | In one sentence |
|---|---|
| **Observe** | Watches and suggests; changes nothing outside its own data. |
| **Assist** | Does reversible things on its own when you have approved them in advance or just asked for them; asks for everything else. |
| **Act** | Does any reversible thing on its own; asks before anything irreversible or privileged. |

The sentences summarize the tables below. Where they differ, the tables are authoritative.

Each mode comes with a list of permissions, in two parts: what Daemian may read, and what it may do.

| Reads | Observe | Assist | Act |
|---|---|---|---|
| Sensors: focus, idle, pressure, power | auto | auto | auto |
| Microphone, only while push-to-talk is held | auto | auto | auto |
| Window titles, as context for captured tasks | auto | auto | auto |
| Notification contents, to classify and summarize them | — | auto | auto |
| System journal and `.pacnew` files, to diagnose problems | — | auto | auto |
| Desktop configuration files | — | auto | auto |

| Actions | Observe | Assist | Act |
|---|---|---|---|
| Capture tasks and show reminders and suggestions (Daemian's own data) | auto | auto | auto |
| Hold non-urgent notifications for a breakpoint | — | auto | auto |
| Run queued background jobs while you are away | — | auto | auto |
| Freeze or thaw apps on your allow-list | — | auto | auto |
| Freeze or thaw any idle app and reclaim its memory | — | ask | auto |
| Pause or unpause rootless Docker containers | — | ask | auto |
| Desktop actions you just dictated or typed (focus, move, switch workspace) | preview | auto | auto |
| Edit desktop configuration, committed to git first | — | ask | auto |
| Terminate a process | — | ask | ask |
| Delete files | — | ask | ask |
| Run an allow-listed root command | — | ask | ask |
| Network access | never | never | never |
| Change its own permission settings | never | never | never |

- **auto:** done without asking. Every action is logged.
- **ask:** a question in the widget.
- **preview:** shows what it *would* do.
- **—:** not done in this mode.

### 6.2 Fixed rules

No mode, configuration or model output can override these rules:

1. **Root always asks.** Privileged commands require polkit authentication every time.
2. **Deleting always asks.**
3. **No network, ever.**
4. **Every decision is logged,** including denials.
5. **Daemian never edits its own permission settings.** It reads `config.toml` but never writes the policy sections.
6. **Unanswered questions time out to deny.**

### 6.3 Configuration

```toml
# ~/.config/daemian/config.toml
mode = "assist"   # observe | assist | act

# Each mode starts from the defaults in §6.1; these lists adjust them.
[modes.assist]
allow = ["notifications.hold", "jobs.run_when_away", "apps.freeze_listed"]
ask   = ["apps.freeze_any", "containers.pause"]

[apps]
freeze_list = ["discord", "slack"]   # apps Assist may freeze without asking
```

### 6.4 Audit log

Each line records one decision and the hash of the previous line:

```json
{"seq":42,"ts":"2026-12-19T13:45:02.118Z","mode":"assist","module":"executor",
 "action":"apps.freeze","target":"app-niri-discord-1234.scope","decision":"auto",
 "result":"ok","prev":"9f2c…","hash":"41ab…"}
```

`hash` is `SHA-256(prev ‖ canonical(entry))`. `daemian audit verify` recomputes the whole chain, so editing or deleting any single entry is detected.

**Limitation.** The log is *tamper-evident*, not *tamper-proof*. A process running as the same user could rewrite the entire chain. Anchoring the newest hash somewhere outside that user's reach is an open question ([§14](#14-risks-and-open-questions)).

### 6.5 Enforcement by the operating system

- **No network** ([ADR 0003](adr/0003-allow-no-network-access.md)).
  - The daemon's systemd unit restricts sockets to Unix sockets with `RestrictAddressFamilies=AF_UNIX`, a seccomp filter. `PrivateNetwork=yes` is added where user units support it.
  - Background jobs do not inherit these settings. They run as transient units started by the systemd user manager, not as children of the daemon, so the executor sets the same restrictions on every job unit it creates.
  - Integration tests assert that `socket(AF_INET, …)` fails inside the daemon's unit and inside a job's unit.
- **Root.**
  - Privileged work goes only through `daemian-helper`. It accepts a fixed set of commands and validates their arguments.
  - Its polkit action uses `auth_admin`, not `auth_admin_keep`, so every use asks again.
- **Further sandboxing.** Options such as `NoNewPrivileges=` and read-only system paths are evaluated in Phase 1.
- **Prompt injection.**
  - Text from notifications, documents or the journal is treated as *data*. It reaches the model only inside delimited context.
  - Model output is parsed into typed proposals through a grammar, and those proposals still go through the policy engine.
  - A notification can never trigger an action by itself.

## 7. Modules

| Module | What it does | Minimum mode |
|---|---|---|
| Task hub | Captures spoken tasks with their context and sorts them into lanes | Observe |
| Notifications | Delivers notifications now, at the next breakpoint or in a digest | Assist |
| Background jobs | Runs queued heavy work while you are away | Assist |
| Guardian | Frees resources held by apps you are not using | Assist |
| Project contexts | Freezes one project's apps and containers and resumes another's | Assist (asks) |
| Maintenance | Local system care around updates you run yourself | Assist |
| Desktop control | Turns your spoken or typed commands into niri actions | Assist |
| Rice customizer | Edits desktop configuration from natural language, with rollback | Assist (asks) |

### 7.1 Task hub

You dictate a task. Daemian attaches context to it: the focused app, the workspace, and the window title, for example a repository or a file. It then sorts the task into one of three lanes:

- **For you.** A reminder delivered at the next suitable breakpoint, or after a time you gave.
- **For a coding assistant.** Daemian writes a ready-to-paste prompt with the captured context, and you run it. Daemian itself never contacts any service.
- **In the background.** A job added to the queue ([§7.3](#73-background-jobs)).

### 7.2 Notifications

Daemian implements `org.freedesktop.Notifications` [[5]](#references) and replaces mako, dunst or swaync. Each notification is shown immediately, held until the next breakpoint, or folded into a digest.

Urgency comes from three sources: the notification's own hints, per-app rules, and your past responses. Digests are summarized by the local model.

### 7.3 Background jobs

A job is a command plus its resource limits and the conditions under which it may run. Examples are document audits with TrustNode, builds, test suites and model evaluations.

- **Runs** only when you are Away, the laptop is on AC power and pressure is low.
- **Freezes** the moment you return.
- **Resumes** during the next away period.

### 7.4 Guardian

Watches memory and CPU pressure through PSI. When resources run short, it frees them from apps you are not using: it freezes them, reclaims their memory or lowers their priority. It never terminates a process without asking.

### 7.5 Project contexts

A context is a named set of apps, workspaces, rootless containers and user services. Switching contexts freezes the previous context's cgroups and pauses its containers, then resumes the new one.

### 7.6 Maintenance (local only)

Because Daemian has no network access, it does not run updates or read the Arch news. What it does:

- Suggests a good moment to update.
- Checks for failed units afterwards.
- Explains new `.pacnew` files.
- Diagnoses errors from the journal with the local model.

### 7.7 Desktop control

Turns your spoken or typed commands into niri IPC actions (focus, move, switch workspace, launch) and into actions on systemd user units, such as starting or stopping development services. It acts only on explicit commands from you.

### 7.8 Rice customizer

Edits niri and widget configuration from natural language. Every edit follows the same steps:

1. Commit the current state to the dotfiles repository.
2. Apply the edit.
3. Validate it with `niri validate`.
4. Let niri reload the configuration.
5. Revert automatically if validation fails.

## 8. Resource budget

**Target machine,** surveyed on 2026-12-19:

| Component | Detail |
|---|---|
| CPU | AMD Ryzen 7 7730U (Zen 3): 8 cores, 16 threads, up to 4.5 GHz, 16 MB of L3 cache |
| Vector instructions | AVX2, FMA and F16C, which llama.cpp and whisper.cpp use. No AVX-512 or AVX-VNNI. |
| GPU | Integrated Radeon graphics only. It reserves 512 MiB of RAM. |
| Memory | 16 GB installed, 15 GiB available to the system |
| Swap | An 8 GiB partition on the NVMe drive. zram is not set up yet ([§9](#9-platform)). |

| Situation | RAM | CPU |
|---|---|---|
| You are using the machine | Under 1 GB for the daemon and its resident models (target) | Under 1 % on average while there is nothing to do |
| You are away | Up to a configurable ceiling that always leaves memory free for the system | Jobs run at idle CPU weight |

**Model sizing (to be benchmarked in Phase 3):**

- **Router:** a small 4-bit-quantized model that fits inside the 1 GB budget.
- **Worker:** a larger model, loaded only while you are away.
- **Speech:** a whisper.cpp model, loaded only while push-to-talk is held.

## 9. Platform

Daemian targets one machine. The table shows what Daemian expects and what the target machine had when it was surveyed on 2026-12-19.

| Component | Daemian expects | Target machine |
|---|---|---|
| Distribution | Arch Linux | Arch Linux, dual boot with Windows |
| Kernel | cgroups v2 with `cgroup.freeze`, `memory.reclaim` and per-cgroup PSI | 7.3.5, with all three |
| Compositor | niri, started through `niri-session` | niri 26.04, running as `niri.service` |
| Delegated cgroup controllers | `cpu`, `memory` and `pids` | Exactly these three |
| Compressed swap | zram, through `zram-generator` | Not set up yet (Phase 2) |
| Out-of-memory handling | `systemd-oomd` | Not running yet (Phase 2) |
| Power state | UPower | UPower 1.91, with AC adapter and battery |
| Root filesystem | Any | ext4 |
| Widget toolkit | Quickshell | Not installed yet (Phase 1) |
| Containers | Docker in rootless mode | Not installed yet (Phase 5) |
| Polkit authentication agent | Any | None installed yet (Phase 6) |

- **niri and app scopes.** Because niri is started through `niri-session`, it runs as `niri.service` and launches each app in its own transient systemd scope, named `app-niri-<app>-<pid>.scope`. Daemian depends on this to freeze apps one by one, and it was confirmed on the target machine. The login session's own scope holds only the greeter and `niri-session`. Some apps create further scopes of their own: kitty puts each shell in a separate `kitty-<pid>-<n>.scope`, so one app can span several cgroups.
- **niri's event stream,** checked with a 45-second capture of normal use (88 events, about two per second):
  - On connect, niri first sends its complete state: workspaces, windows, keyboard layouts, overview, configuration and screencasts. After a restart, Daemian rebuilds its view from this snapshot.
  - Each window carries its process ID, which links the window to its cgroup through `/proc/<pid>/cgroup`.
  - Opening a window and changing its title produce the same event, so the sensor keeps the window list and compares.
  - The only timestamps are on focus changes, from a monotonic clock. The sensor stamps every other event when it arrives, and recorded traces ([§11](#11-testing-and-validation)) store that time.
- **cgroups.** Daemian does not need the `io` controller.
- **zram.** `memory.reclaim` needs somewhere to put the anonymous memory of frozen apps. zram gets a higher priority than the existing swap partition, which stays as a fallback.
- **Out-of-memory handling.** `systemd-oomd` works from the same PSI signals and cgroups as Daemian and remains the last line of defense ([§2](#2-goals-and-non-goals)).
- **Docker in rootless mode.** Containers run as the user, so Daemian can pause them through the user's Docker socket without root. Membership in the `docker` group is equivalent to root and is avoided.
- **Polkit agent.** The helper's prompts need one, and niri does not ship one. The choice is made in Phase 6.
- **Filesystem.** ext4 has no snapshots, so Daemian takes none before updates. Configuration edits are still protected by git ([§7.8](#78-rice-customizer)).

## 10. Technology stack

| Layer | Choice | Why |
|---|---|---|
| Daemon | C++20, CMake | Direct control of Linux interfaces. llama.cpp and whisper.cpp are C/C++. |
| Inference | llama.cpp and whisper.cpp, linked as libraries | CPU inference with fine-grained control: pausing between tokens, saving state, grammars |
| Widget | Quickshell (QML) | Packaged in Arch's `extra` repository. Supports layer-shell and has built-in Unix sockets and JSON. |
| System interfaces | sd-bus (libsystemd), Wayland client, cgroup files | Standard interfaces, with no extra services |
| Configuration | TOML | Readable and comment-friendly |
| Unit tests | GoogleTest, run through CTest ([ADR 0006](adr/0006-use-googletest-for-unit-tests.md)) | Includes GoogleMock for faking sensors and the executor |
| Integration tests and benchmarks | Python 3 and pytest | Drive the daemon from outside, the way a user would |
| Quality | clang-format, clang-tidy, AddressSanitizer, UndefinedBehaviorSanitizer, ThreadSanitizer | Catch errors before they run |
| CI | GitHub Actions | Build, tests and sanitizers on every pull request |

Significant choices are recorded as Architecture Decision Records in `docs/adr/`.

## 11. Testing and validation

1. **Unit tests (C++).**
   - The policy engine, for every action in every mode.
   - The audit hash chain.
   - Protocol parsing.
   - The planner's state machine.
2. **Trace replay.**
   - The real sensors can be swapped for a recorded trace: a JSON Lines file of timestamped niri, idle and PSI events.
   - This makes the planner's decisions deterministic and testable. Example: *given this recorded morning, every non-urgent notification was delivered at a breakpoint.*
3. **Integration tests (Python).**
   - Start the daemon under a test unit with a fake sensor backend and drive it through the socket.
   - Check the real effects: cgroup freeze state and audit entries.
4. **Fault injection.**
   - Kill the daemon with `SIGKILL` in the middle of a job, and verify that jobs stay safe and are recovered on restart.
   - Corrupt an audit entry, and verify the corruption is detected.
   - Create memory pressure, and verify the Guardian reacts.
   - Feed malformed model output, and verify it is rejected.
   - Freeze a process that is stuck in the kernel, and verify the freeze times out and is reported.
5. **Security tests.**
   - Network sockets cannot be opened inside the daemon's unit or inside a job's unit.
   - The helper rejects anything outside its allow-list.
   - Instructions hidden in notification text never produce an action.
6. **Benchmarks.**
   - Yield latency, idle overhead and memory recovered ([§12](#12-metrics)).
   - Scripted and reproducible, with results committed under `bench/results/`.

**CI** runs the build, unit tests, sanitizers and lint on every pull request. Tests that need a real niri session run locally; CI uses the fake backends.

## 12. Metrics

| Metric | Definition | Initial target |
|---|---|---|
| Yield latency | Time from the "user resumed" event until background work is frozen | p95 under 500 ms |
| Idle overhead | Daemon CPU and memory with nothing to do, models not loaded | Under 1 % CPU, under 50 MB RSS |
| Memory recovered | RAM reclaimed from frozen work when you return | Measured |
| Interruptions deferred | Share of non-urgent notifications delivered at a breakpoint rather than immediately | Measured over two weeks of daily use |
| Background work | Hours per week of jobs that ran while you were away | Measured |
| Audit integrity | Share of single-entry edits detected by `audit verify` | 100 % |
| Policy correctness | Actions executed outside what the current mode allows | 0, enforced by tests |

## 13. Roadmap

Each phase ends with something usable and measurable.

| Phase | Delivers | Mode available |
|---|---|---|
| 0. Design | This document, ADRs, repository setup, CI skeleton | — |
| 1. Foundations | Daemon skeleton, configuration, audit log, sensors (niri, idle, PSI, power), socket protocol, CLI, and a first widget that shows state | Observe |
| 2. Executor | Job queue, running only while away, freeze and thaw, memory reclaim, sandboxed unit, yield-latency benchmark | Assist |
| 3. Brain and task hub | llama.cpp and whisper.cpp, push-to-talk, launcher, the three lanes, reminders at breakpoints | Assist |
| 4. Notifications | Notification daemon with hold and digest | Assist |
| 5. Guardian and contexts | Freezing apps, reacting to pressure, project contexts, rootless Docker | Act |
| 6. Maintenance | Root helper through polkit, local maintenance | Act |
| 7. Desktop control and rice | niri commands, configuration edits with git rollback | Act |

## 14. Risks and open questions

### Risks

| Risk | Mitigation |
|---|---|
| **Frozen Wayland clients.** A frozen GUI app stops reading compositor events. If its socket buffer fills up, the compositor may disconnect it, and the app closes. | Test early in Phase 2. Prefer freezing background and non-GUI processes, and keep freezing GUI apps behind the allow-list. |
| **CPU-only inference is too slow** for interactive decisions on the target laptop. | A small router model, grammar-constrained output, and heavy work only while you are away. Benchmark in Phase 3. |
| **Breakpoints are hard to detect.** Published detectors agree with people only part of the time [[1]](#references). | Start with simple observable signals (workspace switch, window closed, return from idle), learn from your responses, and measure. |
| **niri's IPC changes** between versions. | Keep it behind the sensor interface, pin a tested version, and rely on trace-replay tests. |
| **Scope:** eight modules on about 14 hours a week. | Strict phases, each one usable on its own. |
| **Laptop heat and battery.** | Heavy jobs only on AC power by default, and respect PSI. |
| **A process stuck in the kernel** never finishes freezing. | A freeze timeout, reported to the user. |

### Open questions

1. Which router, worker and speech models to use. The hardware is known ([§8](#8-resource-budget)); the choice waits on the Phase 3 benchmarks.
2. ~~The filesystem for pre-update snapshots.~~ **Resolved:** the root filesystem is ext4, which has no snapshots ([§9](#9-platform)).
3. How to anchor the audit log's newest hash outside the user's reach.
4. The JSON library. To be settled in an ADR. ~~The unit-test library.~~ **Resolved:** GoogleTest ([ADR 0006](adr/0006-use-googletest-for-unit-tests.md)).
5. Whether background inference should keep running at reduced speed while you are active, instead of freezing. CPU inference is limited mainly by memory bandwidth, so it may slow the desktop even at idle CPU weight. To be measured after Phase 2.

---

## Glossary

| Term | Meaning |
|---|---|
| **Breakpoint** | A natural boundary between tasks, when an interruption costs the least. |
| **Away** | The user has been idle for longer than a threshold. |
| **cgroup** | A Linux control group: a set of processes whose resources the kernel accounts for and limits together. |
| **Freeze** | Stopping every process in a cgroup at once with `cgroup.freeze`, which can be reversed instantly. |
| **PSI** | Pressure Stall Information: how much time tasks spend waiting for CPU, memory or I/O. |
| **Layer-shell** | The Wayland protocol that lets bars and widgets sit above or below normal windows. |
| **ADR** | Architecture Decision Record: a short document explaining one design decision. |

## References

1. S. T. Iqbal and B. P. Bailey. *Oasis: A Framework for Linking Notification Delivery to the Perceptual Structure of Goal-Directed Tasks.* ACM Transactions on Computer-Human Interaction, 2010.
2. Linux kernel documentation: [Control Group v2](https://docs.kernel.org/admin-guide/cgroup-v2.html) and [PSI: Pressure Stall Information](https://docs.kernel.org/accounting/psi.html).
3. Wayland protocol: [ext-idle-notify-v1](https://wayland.app/protocols/ext-idle-notify-v1).
4. niri wiki: [IPC](https://github.com/niri-wm/niri/wiki/IPC).
5. freedesktop.org: [Desktop Notifications Specification](https://specifications.freedesktop.org/notification/latest/).
6. [llama.cpp](https://github.com/ggml-org/llama.cpp), [whisper.cpp](https://github.com/ggml-org/whisper.cpp) and [Quickshell](https://quickshell.org/).
