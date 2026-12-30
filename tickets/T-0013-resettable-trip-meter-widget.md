---
id: T-0013
title: Resettable trip meter widget
type: feature
state: done
tier: standard
created: 2026-12-27
updated: 2026-12-30
depends: [T-0003]
context: []
commits: [181ad84, 5687c10]
functional_test: confirmed
---

## Goal

On a campsite you want to see how much shore power you have used since you arrived, and what it costs, without editing anything in Home Assistant.

## Context

The widget does no maths on power values. It takes an entity that already counts up (for example an integral sensor in kWh), remembers its reading at start and shows the gain since. Its state is kept in `/data/trips.json`.

## Scope

Start, pause, resume, reset to zero by long press. Optional price per unit, adjustable on the panel in steps of 0.1 ct, with the cost next to it.

## Acceptance criteria

- [x] The meter counts only while it runs
- [x] Reset needs a long press
- [x] Count, running time and price survive a restart
- [x] The price can be changed on the panel and the cost follows
- [x] The count never goes down
- [x] A source that is a momentary reading is pointed out on the card

## Verification

Rendered in all states. Verified on the maintainer's device (Raspberry Pi 5 with 1 GB RAM, Home Assistant OS, Touch Display 2 in portrait): counting works with an integral sensor. Not confirmed there: the warning for sources with state class `measurement`, and the behaviour across a restart.

## Functional test

- [x] Use a source with state class `measurement` (for example a power sensor in W) for a trip meter: the card points this out.
- [x] Restart the app while a trip meter with a price is running: count, running time and price are still there.

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.
- 2026-12-30 maintainer: functional test, ticked item(s) 1, 2. ticked on GitHub
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

Versions 0.4.0 and 0.4.1. The second came from a real mix-up: with a power sensor in W as source the count jumped between 1 and 0. A lower reading is now treated as a reset of the source.
