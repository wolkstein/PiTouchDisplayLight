---
id: T-0016
title: Confirm on the device that a tap on the dark display only wakes it
type: investigation
state: done
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [pi_touch_display_light/src/main.c, docs/development/architecture.md]
commits: [5947fd3]
---

## Goal

The maintainer saw a button react to the tap that woke the display. Version 0.3.2 added a second guard. Confirm on the device that it holds.

## Context

Two guards exist: `lv_indev_wait_release` on wake-up in `main.c`, and every click handler returns early while `ptdl_screen_off` is set. A tap short enough to be pressed and released within one input read was the suspected gap.

## Scope

Only the check, and a fix if it still fails. This needs the real display; an agent cannot verify it alone and has to ask the maintainer to try it.

## Acceptance criteria

- [x] The maintainer has tried several taps on buttons while the display was off, and none switched anything

## Verification

On the device: let the display switch off, tap a button position, watch the entity in Home Assistant.

## Log

- 2026-12-28 wolkstein: ready -> in_progress. The maintainer reported the try on the device; recording it in the main checkout
- 2026-12-28 wolkstein: Device, 28 December 2026 (0.5.3 is the current version; the maintainer did not name the installed one): six rounds with the display switched off, tapping keys and widget buttons. Each time the first touch only woke the display and nothing switched; the event appears to be swallowed completely
- 2026-12-28 wolkstein: in_progress -> review. Acceptance criterion met by the maintainer's try; no code change
- 2026-12-28 wolkstein: review -> done. Reviewed by the planner: the criterion asks only for the maintainer's try, which was done six times without a miss; nothing was built

## Result

Both guards hold on the device: in six rounds a tap on keys and widget buttons of the dark display only woke it and switched nothing. No fix was needed and no code changed. This also confirms the functional test of T-0005.
