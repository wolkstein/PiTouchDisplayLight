---
id: T-0007
title: Connect to Home Assistant without blocking the panel
type: bug
state: done
tier: standard
created: 2026-12-27
updated: 2026-12-28
depends: [T-0003]
context: []
commits: [ded708c]
functional_test: confirmed
---

## Goal

After a restart of Home Assistant the app was stopped several times with `Stopped by signal 15 after 7 s`. The connection attempt ran in the main loop and could block it.

## Context

The cause of the stops was never proven. The blocking connect was found while looking for it and is a defect either way.

## Scope

Connecting moves to a helper thread; the main loop only polls its result.

## Acceptance criteria

- [x] The panel keeps drawing and reacting while a connection attempt hangs
- [x] Reconnecting works when the server appears later

## Verification

Tested against the mock server: server reachable, nothing listening, unresolvable host. The effect on the start failures after a Home Assistant restart is NOT confirmed, see T-0015.

## Functional test

- [x] Restart Home Assistant: the app is not stopped during its start (before: `Stopped by signal 15 after 7 s`) and the panel connects again.

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.
- 2026-12-28 wolkstein: Device, 0.5.3, 28 December 2026: the maintainer restarted Home Assistant; the app kept running and the panel connected again
- 2026-12-28 maintainer: functional test pending -> confirmed. Restart of Home Assistant tried by the maintainer

## Result

Version 0.2.3.
