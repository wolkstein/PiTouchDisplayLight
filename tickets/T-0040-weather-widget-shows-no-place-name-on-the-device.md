---
id: T-0040
title: Weather widget shows no place name on the device
type: bug
state: draft
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [pi_touch_display_light/src/ui_weather.c, pi_touch_display_light/src/ha.c, pi_touch_display_light/src/ui.c, docs/development/workflow.md]
commits: []
---

## Goal

Find out, with evidence, why a weather widget with `location` set shows no place name on the device, and fix it. The device check of T-0006 failed on 28 December 2026.

## Context

What the code does today, read on 28 December 2026 and not yet contradicted by anything:

- `config.c` copies the option `location` into the widget; `register_entities` in `ha.c` subscribes to that entity as to any other.
- `weather_update` in `ui_weather.c` shows the state of that entity. It shows nothing when `is_unavailable` holds: the entity is not in the table, has had no state yet, or its state is `unavailable` or `unknown`.
- The large widget has its own label for the place; the compact one appends it to the date line.
- With demo data (`--snapshot` with demo) the name is drawn, so the drawing itself works.

Not known yet, to be asked of the maintainer before anything is changed: which kind of entity is configured (its domain, not its name), what state Home Assistant shows for it under Developer tools, whether the large or the compact widget is used, and the line `watching N entities` of the log. Possible causes that nobody has shown: the entity has state `unknown`, the entity id does not exist, the entity table is full (`PTDL_MAX_ENTITIES`), the name sits in an attribute and not in the state.

The running app does not log entity states; `State: id = state` is only printed in snapshot mode.

## Scope

Follow "Debugging" in `docs/development/workflow.md`: evidence first. If the maintainer's answers do not show the cause, the first change is a log line that names a `location` entity that is configured but has no usable state. No fix on a guess. Not in scope: looking up place names from a position.

## Acceptance criteria

- [ ] The cause is shown by evidence and written into this ticket
- [ ] With a `location` entity whose state is a place name, the widget shows that name on the device, or the ticket says why the configuration cannot work and the documentation says what is needed

## Verification

_To be filled in after the work._

## Device check

_To be written once the cause is known._

## Log

## Result
