---
id: T-0016
title: Confirm on the device that a tap on the dark display only wakes it
type: investigation
state: ready
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [pi_touch_display_light/src/main.c, docs/development/architecture.md]
commits: []
---

## Goal

The maintainer saw a button react to the tap that woke the display. Version 0.3.2 added a second guard. Confirm on the device that it holds.

## Context

Two guards exist: `lv_indev_wait_release` on wake-up in `main.c`, and every click handler returns early while `ptdl_screen_off` is set. A tap short enough to be pressed and released within one input read was the suspected gap.

## Scope

Only the check, and a fix if it still fails. This needs the real display; an agent cannot verify it alone and has to ask the maintainer to try it.

## Acceptance criteria

- [ ] The maintainer has tried several taps on buttons while the display was off, and none switched anything

## Verification

On the device: let the display switch off, tap a button position, watch the entity in Home Assistant.

## Log


## Result


