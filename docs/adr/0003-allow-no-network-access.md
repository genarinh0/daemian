# 0003. Allow no network access and enforce it in the operating system

- **Status:** Accepted
- **Date:** 2026-12-19

## Context

Daemian reads sensitive data: window titles, notification contents, the system journal and, while push-to-talk is held, the microphone. It also passes untrusted text from notifications, documents and the journal to a local model, and that text can try to manipulate the model through prompt injection. If the daemon could reach the network, a bug or a manipulated model could send this data out.

A promise in the code that Daemian never connects anywhere cannot be checked from outside. One of the design's principles is that boundaries are enforced by the operating system wherever possible, not by promises ([design §6](../design.md#6-permission-model)).

## Decision

Daemian has no network access of any kind, with no exceptions: no updates, no model downloads, no telemetry and no cloud models. The user provides the model files.

The operating system enforces this through the systemd unit that runs the daemon:

- `RestrictAddressFamilies=AF_UNIX` installs a seccomp filter that lets the daemon open Unix sockets only.
- `PrivateNetwork=yes` is added where user units support it.
- An integration test asserts that opening an `AF_INET` socket fails inside the unit.

## Alternatives considered

- **Allow specific exceptions,** such as model downloads or web search. Each exception widens what an attacker or a misbehaving model can reach, while "no network, no exceptions" is simple enough to verify.
- **Enforce it only in Daemian's own code,** by never linking a networking library. This cannot be verified from outside, and a dependency could still open a connection.
- **Use a firewall rule,** for example with nftables. It needs root to set up, lives outside the service it protects and is easy to misconfigure. A unit's restrictions travel with the service.

## Consequences

- Daemian cannot update the system, download models or read the Arch news. Maintenance is limited to local work ([design §7.6](../design.md#76-maintenance-local-only)).
- The unit's filter covers the daemon's own processes only. Background jobs run as transient systemd units, which the systemd user manager starts, so they do not inherit the daemon's filter. The executor must apply the same restriction to every unit it creates.
- As a result, jobs that need the network, such as a build that downloads its dependencies, cannot run through Daemian.
- The claim is testable: the integration test fails if the restriction is ever removed.
