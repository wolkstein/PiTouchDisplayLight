---
id: T-0039
title: Integration widgets: a separate place for widgets that depend on an integration
type: feature
state: draft
tier: complex
created: 2026-12-28
updated: 2026-12-28
depends: [T-0032, T-0048]
context: []
commits: []
---

## Goal

The widgets so far are general: they show any entity of a kind (a number, a switch, weather). The maintainer wants a second family, decided on 28 December 2026: integration widgets, built for one device or integration, for example a widget for the Afery power bank that is connected through ESPHome. They are allowed and wanted, but they must not be mixed with the standard widgets, because they only work when Home Assistant is set up in a certain way. Give them their own place in the code and in the editor, and make every one of them state what it depends on.

## Context

To be completed by the planner when T-0032 is done (each widget owns its state, a table connects the widgets to the common part), because that table is what an integration widget plugs into.

What the maintainer said:

- An integration widget depends on settings that only come with the integration: entities with certain meanings, and helpers the user has to create.
- The example at hand: the Afery power bank needs a difference sensor made as a template helper (total input minus DC input gives AC input), and its ESPHome description names two sensors misleadingly: "Total Output" is in fact the AC output, and "Output" is everything, DC channels and AC together. A widget for it is correct only with this knowledge.
- Therefore each integration widget lives in its own folder inside a folder for integration widgets, and that folder holds a file listing its dependencies.

The planner's first thoughts, to be checked then: a directory such as `src/integrations/<name>/` with the widget's `.c` and `.h` and a `REQUIREMENTS.md` (integration and version it was written against, the entities it expects and what each really means, helpers to create with their settings, known quirks); the editor lists these widgets in a group of their own and shows the requirements before one is added; `DOCS.md` gets a section per integration widget. To be decided with the three project rules in mind: whether all integration widgets are compiled into the one image (simple, but every user carries every widget; the size limit of T-0027 applies) or chosen at build time. How a widget takes several entities, which the standard widgets do not, is part of the design.

Decided so far with the maintainer on 29 December 2026 for the power bank widget, which shapes this ticket:

- The widget does the arithmetic the integration leaves to the user, so no template helper is needed: DC output = "Output" minus "Total Output" (which is the AC output), AC input = total input minus DC input unless the integration's own AC input value proves reliable.
- It shows bars for DC in, AC in, DC out, AC out and the totals beside them, plus the battery level and the remaining time, all in one compact widget.
- Planner's proposal, not yet confirmed: the user enters only the prefix that ESPHome gives all entities of the device, and the widget appends the known endings (`_dc_input_power`, `_total_input_power`, `_output_power`, `_total_output_power`, `_battery`, `_remaining_hours`, `_time_to_full_charge`). All integration widgets are compiled into the one image; the size limit guards it.
- Open: the full scale of the bars, and what to show while charging.

After T-0032 a widget is two files with a record (`wdef_t`) and one line in the table `defs` of `ui.c`; see `docs/development/architecture.md`.

## Scope

Not written yet. This ticket sets up the structure and the rules, with one small example to prove it; the Afery power bank widget itself is a ticket of its own after it.

Not in scope: moving any standard widget.

## Acceptance criteria

- [ ] _An observable result_

## Verification

_How it is checked: commands, what to look at. After the work: what was actually run and what
could not be verified (for example anything that needs the real display)._

## Device check

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py device T-0039 pending_

## Log

## Result

