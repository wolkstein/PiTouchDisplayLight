---
id: T-0032
title: Each widget owns its state, and a table connects the widgets to the common part
type: chore
state: draft
tier: complex
created: 2026-12-28
updated: 2026-12-28
depends: [T-0028]
context: []
commits: []
---

## Goal

After T-0028 every widget has its own `.c` and `.h`, but two things still tie them together: one struct `wui_t` holds the LVGL objects of all widget types, and the common part of `ui.c` dispatches by `switch` on the widget type. Adding a widget therefore still means editing shared code in several places. Make a widget self-contained: its state is its own, and the common part learns about it from one line in a table.

## Context

To be completed by the planner when T-0028 is done, from the files as they are then: how `wui_t` is used by each module, where `ui.c` switches on the type (build, update, destroy, sizes, press), and which per-widget state lives in file-level statics today (places, trip meter). The context list is filled in then, too.

Intended design, to be confirmed against the code: each module defines its own state struct, allocated in its build function and reached through `w->ui`; a small common header part (the card object and what the common code needs) comes first in every such struct. A `const` table in `ui.c` maps each widget type to `{build, update, destroy, ...}` taken from the widget headers. Adding a widget then means: two new files, one line in the table, the type in `ptdl.h` and `config.c`, the editor, and a check layout.

Notes from the builder of T-0028 (28 December 2026), to be used when this ticket is written:

- Two fields of `wui_t` have two meanings: `d` is the gauge diameter and "wide layout" in the
  trip meter; `track_w` is the track width in weather and the inner width in places.
- Widget details still in `ui.c`: the clock timer updates the trip meter once a minute, places
  every second and weather when `u->clock` is set; `ptdl_ui_destroy` deletes the switch's
  `pending` timer; `widget_build` sets the switch card's border and padding; `ptdl_ui_press`
  and `ptdl_ui_energy_changed` test for a widget type.
- The table probably needs build, update, tick and destroy. The functions of energy,
  `value_build` and `places_update` have shorter signatures than the others.
- Places keeps `pl_cat`, `pl_radius` and `pl_item` in file-level statics shared by all places
  widgets. They survive a reload; moving them into the widget would reset the chosen category
  and radius on every save in the editor. This has to be decided, not to happen by accident.
- `ptdl_ui_places_changed` and `ptdl_ui_places_wiki_changed` live in `ui_places.c`.
- No picture or test runs the tap handlers of the trip meter and of places; `--press` reaches
  only switches and footer buttons. A test aid for them would make this ticket safer.

## Scope

Not written yet: this ticket is a draft until T-0028 is done.

Not in scope: any visible change. The pictures of `tools/check.py render` must be byte-identical before and after, and the memory limit of T-0027 must hold without being raised.

## Acceptance criteria

- [ ] _An observable result_

## Verification

_How it is checked: commands, what to look at. After the work: what was actually run and what
could not be verified (for example anything that needs the real display)._

## Device check

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py device T-0032 pending_

## Log

## Result

