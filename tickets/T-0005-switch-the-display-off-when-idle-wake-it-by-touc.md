---
id: T-0005
title: Switch the display off when idle, wake it by touch
type: feature
state: done
tier: standard
created: 2026-12-27
updated: 2026-12-28
depends: [T-0003]
context: []
commits: [8e9dee3, 3c3610c, 57f262f]
functional_test: confirmed
---

## Goal

Save power: the display goes dark after a configurable idle time, the touch stays active and wakes it.

## Context

The DPMS property of the DRM connector is set with `drmModeConnectorSetProperty`. The LVGL DRM driver's data begins with `int fd; uint32_t conn_id`, which is what `power_init` relies on. Invalidations restart LVGL's refresh timer, so pausing that timer is not enough.

## Scope

Option `screen_off_minutes`; the touch that wakes the display must not operate anything.

## Acceptance criteria

- [x] The display switches off after the configured time
- [x] A touch switches it on again
- [x] No drawing and no error lines while it is off
- [x] The waking touch does not press a button

## Verification

Verified on the maintainer's device (Raspberry Pi 5 with 1 GB RAM, Home Assistant OS, Touch Display 2 in portrait): off after two minutes, power draw fell from 6 W to 3 W, a touch wakes it at once. The error lines of 0.2.1 are gone from later logs. That a tap on the dark display no longer switches anything was confirmed on the device on 28 December 2026, see the log and T-0016.

## Functional test

- [x] With the display switched off, tap where a button is: the tap only wakes the display and nothing switches (version 0.3.2 or later; the same try as T-0016).

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.
- 2026-12-28 wolkstein: Device, 28 December 2026 (0.5.3 is the current version; the maintainer did not name the installed one): six rounds with the display switched off, tapping keys and widget buttons. Each time the first touch only woke the display and nothing switched; the event appears to be swallowed completely
- 2026-12-28 maintainer: functional test pending -> confirmed. Six rounds on the device, reported by the maintainer

## Result

Versions 0.2.1, 0.2.2 (drawing disabled with `lv_display_enable_invalidation` while off; before that the log filled with `drmModeAtomicCommit failed`), 0.3.2 (buttons ignore clicks while the display is flagged off, in addition to `lv_indev_wait_release`).
