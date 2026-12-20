# 0005. Let the model propose and a policy engine decide

- **Status:** Accepted
- **Date:** 2026-12-19

## Context

Daemian uses a local language model to classify events, write summaries and propose actions. Its output cannot be trusted: the model can be wrong, and text it reads from notifications, documents or the journal can try to steer it through prompt injection. At the same time, Daemian can take actions with real effects, such as freezing apps, terminating processes, editing configuration and running privileged commands.

The user also has to be able to tell at a glance what Daemian may do on its own.

## Decision

The model never acts. Its output is constrained by a grammar so that it always parses into a typed *proposal*: the kind of action, its target, whether it is reversible and whether it needs root ([design §5.2](../design.md#52-core-components)).

A policy engine evaluates every proposal against:

- the current global mode, **Observe**, **Assist** or **Act**, each with a table of what is done automatically, what is asked and what is not done ([design §6.1](../design.md#61-modes));
- fixed rules that no mode, configuration or model output can override: root always asks, deleting always asks, there is no network, every decision is logged, Daemian never edits its own permission settings, and unanswered questions time out to deny ([design §6.2](../design.md#62-fixed-rules)).

The engine answers **allow**, **ask** or **deny**. Only allowed actions reach the executor. Modules never call the executor directly, and every decision is written to the audit log.

## Alternatives considered

- **Let the model call tools directly,** the usual pattern for agents. A single successful prompt injection would lead straight to execution.
- **Ask before every action.** This defeats the purpose of working while the user is away, and it trains the user to approve without reading.
- **Give each module fine-grained permissions, without global modes.** This is flexible but impossible to understand at a glance. With modes, the user can still adjust the defaults in the configuration file ([design §6.3](../design.md#63-configuration)).

## Consequences

- Every new kind of action needs a policy entry and tests for every mode ([design §11](../design.md#11-testing-and-validation)).
- The model can do only what is modelled as an action kind. This is less flexible than free tool use, on purpose.
- Actions that need a question do not happen while the user is away, because unanswered questions become denials.
- The policy engine is the most security-critical component, so it is among the first to be unit-tested.
