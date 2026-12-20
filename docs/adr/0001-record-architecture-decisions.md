# 0001. Record architecture decisions

- **Status:** Accepted
- **Date:** 2026-12-19

## Context

Daemian's significant decisions were made during the design phase, in conversations that are not part of the repository. The [design document](../design.md) describes the current design and is edited whenever the design changes, so the reasons behind a choice, and the options it was chosen over, are lost as the document evolves.

Commit messages and pull request descriptions record changes, not decisions. They are spread across the history and hard to look up later.

## Decision

Record each significant decision as an Architecture Decision Record (ADR) in `docs/adr/`, following the format described by Michael Nygard in [Documenting Architecture Decisions](https://cognitect.com/blog/2011/11/15/documenting-architecture-decisions), with an added section for the alternatives that were considered.

- Each file records one decision and is named `NNNN-short-title.md`, numbered in order. Numbers are never reused.
- Each record has a status, a date, and the sections Context, Decision, Alternatives considered and Consequences.
- An accepted record is not rewritten. A change of mind is recorded in a new ADR that supersedes the old one, and the old record's only edit is its status: *Superseded by ADR NNNN*.
- ADRs are added and reviewed through pull requests, like any other change.

## Alternatives considered

- **Keep the reasons in the design document.** They would be overwritten as the design changes.
- **Rely on commit messages and pull request descriptions.** There is no single place to look, and a decision often spans several changes.
- **Use the GitHub wiki.** It lives outside the repository, is not reviewed through pull requests and is not versioned with the code.

## Consequences

- Each significant decision takes a short document to write.
- Anyone reading the project later can see why it is built the way it is and which options were rejected.
- The design document can stay focused on how Daemian works, with the reasoning in ADRs.
