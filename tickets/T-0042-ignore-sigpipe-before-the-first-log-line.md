---
id: T-0042
title: Ignore SIGPIPE before the first log line
type: bug
state: draft
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [pi_touch_display_light/src/main.c]
commits: []
---

## Goal

The app must not die without a trace when its standard output is already gone at the start.

## Context

`main` in `main.c` writes the version line and the `System:` line before it calls `install_signal_handlers()`, which is where SIGPIPE is set to be ignored. A write to a closed pipe before that ends the process silently. Noticed by the builder of T-0041 while reading; it was not tried, and nothing shows that it ever happened on the device.

## Scope

Only what the goal says: ignore SIGPIPE (or install the handlers) before the first line is written. First show the fault by a try, as "Debugging" in `docs/development/workflow.md` asks.

## Acceptance criteria

- [ ] Started with standard output already closed, the app runs on; before the change the same try ends it

## Verification

_To be filled in after the work._

## Log

## Result
