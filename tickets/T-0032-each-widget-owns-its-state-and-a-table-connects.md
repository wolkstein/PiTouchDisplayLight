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

