---
id: T-0011
title: Leave a trace when a stop request is not handled in time
type: feature
state: done
tier: small
created: 2026-12-27
updated: 2026-12-28
depends: [T-0002]
context: []
commits: [6bc4f35]
functional_test: pending
---

## Goal

Restarts without any closing line in the log cannot be told apart: a blocked main loop that the Supervisor kills, or something else. Make the first case visible.

## Context

A normal stop logs `Stopped by signal N`. If the main loop is blocked, nothing was logged and the Supervisor killed the process after its timeout.

## Scope

An alarm armed by the stop signal exits after four seconds with a log line.

## Acceptance criteria

- [x] A blocked main loop leads to the line `forced exit` in the log
- [x] A normal stop still ends cleanly

## Verification

Normal stop tested in a container (exit code 0). The forced path was not triggered in a test.

## Functional test

- [ ] A stop that is not handled in time leaves `forced exit` in the log (no way to provoke it on the panel is known; tick it once it was seen).

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.

## Result

Version 0.3.2.
