---
id: T-0087
title: A failed switch-on of the display leaves the panel dark and deaf until the app restarts
type: bug
state: in_progress
tier: small
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0086]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/main.c]
commits: []
functional_test: pending
---

## Goal

When the display is off and switching it on fails once, the app gives up on display power for
good while it still believes the display is off: nothing is drawn and no touch is taken until the
app is restarted.

## Context

Found by a read of the code (T-0082), traced, not reproduced; how often the call fails on the
device is not known.

`screen_power` in `main.c` returns false when `drmModeConnectorSetProperty` fails, before it
changes `ptdl_screen_off` and before it enables invalidation again. The main loop then sets
`power_fd = -1` ("give up after a failure"), so `screen_power` is never tried again. After a failed
switch-off that is right: the display stays on. After a failed switch-on `ptdl_screen_off` stays
true, every click handler returns early and invalidation stays disabled.

## Scope

A failed switch-on must not leave the app in the off state: either it is tried again with the next
touch, or the app goes back to drawing and taking touches with a log line that says so. Choose the
simpler one that cannot loop or flood the log, and say why. The scripted finger
(`tools/check/touch/finger.c`) repeats what `screen_power` does; change it with it if needed.

A line under 0.7.6 in `CHANGELOG.md`; no new version.

## Acceptance criteria

- [ ] After a failed switch-on the panel draws and takes touches again, at the latest with the next touch
- [ ] A call that keeps failing writes its log line once, not with every pass
- [ ] `python3 tools/check.py` passes

## Verification

A failing call cannot be made on a real display here. Say how the path was tried (a scratch build
in which the call fails once), and what the log and the picture showed.

## Functional test

- [ ] With 0.7.6 the display goes off when idle and comes back on a touch, as before

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0087

## Result
