---
id: T-0015
title: Find out why the app restarts without a closing log line
type: investigation
state: blocked
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: [T-0011, T-0007]
context: [pi_touch_display_light/src/main.c, pi_touch_display_light/src/ha.c, docs/development/architecture.md]
commits: []
---

## Goal

The app has restarted several times without `Stopped by signal` or `FATAL` in its log: once in version 0.1.0, three times after a Home Assistant restart (`Stopped by signal 15 after 7 s`), and twice on 27 December 2026 during normal use. Find the cause.

## Context

What is known: saving in the editor does not restart the process (it rebuilds the panel in place), so the restarts of 27 December were not caused by that. Repeated rebuilding was stress-tested and run under valgrind without findings. Since 0.2.3 connecting no longer blocks the main loop, since 0.3.2 a blocked main loop leaves the line `forced exit`. Not known: whether the Supervisor stops the app (its log would say so), whether the watchdog was involved, whether memory ran out on the 1 GB device.

## Scope

Diagnosis first. A fix belongs to this ticket only if it is small; otherwise write a new ticket.

## Acceptance criteria

- [ ] The cause of the restarts is named, with the log lines that show it
- [ ] Either a fix is in place or a follow-up ticket describes it

## Verification

Needs the logs of the app and of the Supervisor from the device after a cold start and after a night of running.

## Log

- 2026-12-28 planner: BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).

## Result


