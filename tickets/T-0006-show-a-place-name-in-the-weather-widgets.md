---
id: T-0006
title: Show a place name in the weather widgets
type: feature
state: done
tier: small
created: 2026-12-27
updated: 2026-12-29
depends: [T-0004]
context: []
commits: [c0fe8d8]
functional_test: confirmed
---

## Goal

The weather should say where it is for, because the camper moves.

## Context

The app must never send the position to an internet service on its own. The name therefore comes from an entity of Home Assistant whose state is the place name.

## Scope

Widget option `location`.

## Acceptance criteria

- [x] Both weather widgets show the state of the configured entity as place name

## Verification

Rendered with demo data. Not yet verified with a real entity on the device.

## Functional test

- [x] Set `location` of a weather widget to a real entity whose state is a place name: the widget shows that name.

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.
- 2026-12-28 wolkstein: Device, 28 December 2026: the maintainer reports that the weather widget shows no place name. Functional test stays pending; the cause is not known yet, see T-0040
- 2026-12-28 wolkstein: The try of 28 December 2026 was made with an empty location field (see T-0040), so it was not a try of this item. Functional test stays pending until an entity with a place name exists
- 2026-12-29 wolkstein: Device, 0.5.4, 29 December 2026: with location set to a sensor whose state is the name of the town (fed by OpenStreetMap, see T-0043) the weather widget shows that name
- 2026-12-29 maintainer: functional test pending -> confirmed. Seen on the display by the maintainer

## Result

Part of version 0.2.1.
