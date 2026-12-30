---
id: T-0010
title: Buttons show that they wait for the confirmed state
type: feature
state: done
tier: small
created: 2026-12-27
updated: 2026-12-30
depends: [T-0003]
context: []
commits: [cac7fa3]
functional_test: confirmed
---

## Goal

A button must only ever show the state the device really has. When the answer takes time, the button should not look dead.

## Context

A tap only sends the service call. The colour changes when Home Assistant reports the new state through the entity subscription.

## Scope

After a tap the button shows `...` until the state arrives, at most ten seconds.

## Acceptance criteria

- [x] A tapped button shows that it is waiting
- [x] It returns to the last known state when nothing comes back

## Verification

Built and rendered. On the device the power bank answers so fast that the waiting state is hardly visible; the fallback after ten seconds was not exercised there.

## Functional test

- [x] Tap a button whose new state does not come back (for example its device is unreachable): after ten seconds it stops showing `...` and shows the last known state.

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.
- 2026-12-28 wolkstein: Device, 28 December 2026: the maintainer could not produce the case yet. The only switch in use answers at once; no button with a missing or faulty entity has been tried. Functional test stays pending
- 2026-12-30 maintainer: functional test, ticked item(s) 1. ticked on GitHub
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

Part of version 0.3.1.
