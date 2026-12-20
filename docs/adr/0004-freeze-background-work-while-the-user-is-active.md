# 0004. Freeze background work while the user is active

- **Status:** Accepted
- **Date:** 2026-12-19

## Context

Daemian runs heavy background work, such as builds, test suites and local model inference, while the user is away ([design §7.3](../design.md#73-background-jobs)). When the user returns, the machine has to be theirs again quickly: the target yield latency is under 500 ms at the 95th percentile ([design §12](../design.md#12-metrics)).

Lowering the work's priority is not enough. CPU inference is limited mainly by memory bandwidth, so a job running at idle CPU weight can still slow the desktop. A running job also keeps its memory, which the user's own work may need.

## Decision

When the user becomes active, Daemian freezes each background job's cgroup completely through `cgroup.freeze` and pushes its memory out through `memory.reclaim`. The job is thawed at the next away period. Nothing keeps running at reduced speed while the user is active.

## Alternatives considered

- **Throttle the work** with `cpu.weight` or `cpu.max`. CPU limits do not cap memory bandwidth, so the desktop can still slow down. Whether throttled inference is acceptable stays open as question 5, to be measured after Phase 2 ([design §14](../design.md#14-risks-and-open-questions)).
- **Stop each process with `SIGSTOP`.** This is not atomic: a process that forks while the others are being stopped can escape. A cgroup freeze stops the whole group at once.
- **Kill the job and restart it later.** Any work done so far is lost unless the job saves checkpoints.
- **Use static priorities** with `nice` or `ionice`. They do not react to whether the user is present.

## Consequences

- Background jobs make no progress while the user is active. They advance only during away periods.
- Reclaimed memory needs somewhere to go, so the platform requires zram ([design §9](../design.md#9-platform)).
- A freeze is undone instantly, but a process stuck in the kernel may never finish freezing. Daemian needs a freeze timeout and reports when it expires.
