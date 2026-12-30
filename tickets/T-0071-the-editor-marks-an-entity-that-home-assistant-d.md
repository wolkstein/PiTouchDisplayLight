---
id: T-0071
title: The editor marks an entity that Home Assistant does not know
type: feature
state: draft
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [pi_touch_display_light/web/editor.html, tools/check/editor.js]
commits: []
---

## Goal

When an entity that a widget shows is renamed or deleted in Home Assistant, or its id was
mistyped, the layout editor shows nothing unusual: it marks only empty entity fields (T-0055).
The fault is seen on the display alone, as a grey widget with a dash. The editor marks a field
whose entity Home Assistant does not know, as a hint, so that the cause is found where it is
repaired.

## Context

- Seen by the maintainer on 30 December 2026, twice: a footer button with a deliberately
  mistyped entity was grey on the display, and after helpers were removed in Home Assistant the
  editor could not say which widgets had lost their entity.
- `web/editor.html` already loads the list of entities from `api/entities` for the suggestions
  (around line 299), and has the general mark `attention(label, input, note)` (line 164) that
  T-0055 uses for empty fields and T-0064 for a hold time that is not a number.
- The list can be missing or old: the app answers from what Home Assistant sent last, and the
  editor has a refresh. An entity can also be absent for a good reason (a device that is
  switched off does not remove its entity, but an integration that is not loaded does).

## Scope

To be worked out when this is planned:

- A field whose value is not in the loaded list gets the mark and a line such as
  "Home Assistant does not know this entity". It is a hint: saving stays possible, the status
  line names how many fields are concerned.
- No mark while the list is not loaded or is empty; no mark on empty optional fields.
- All fields that take an entity: the widgets' main entity, the extra ones (weather location,
  the fields of the integration widgets, places position), the footer buttons.
- A case in `tools/check/editor.js`.

Not part of it: checking the entity on the display side, and refusing to save.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Functional test

_To be written with the plan; it needs the maintainer's browser._

## Log

- 2026-12-30 planner-fable: drafted on the maintainer's wish.

## Result
