---
id: T-0055
title: The editor shows which widget lacks an entity and is not saved
type: feature
state: draft
tier: standard
created: 2026-12-30
updated: 2026-12-30
depends: []
context: []
commits: []
---

## Goal

When the layout is saved, the editor leaves out every widget that has no entity (its save function keeps only `energy`, `places` and widgets with an entity) and says nothing: the status says "Saved", and the widget is gone on the panel and, after a reload, in the editor. The maintainer lost an `aferiy_p280` widget that way on 29 December 2026. The user must see, before saving, which widget needs an entity, and understand why some need none.

Which types need one: all except `energy` (reads the energy dashboard) and `places` (an empty field means `zone.home`, the location of Home Assistant). A weather widget does need its weather entity; only its place name is optional.

Idea of the planner, to be decided with the maintainer when this is written out: no dialog. A widget whose required entity is empty shows, in its card in the editor, an orange line under the field ("Choose an entity, otherwise this widget is not saved") and an orange border on the field; types that need none show under the type what they use instead ("Needs no entity: reads the energy dashboard of Home Assistant"). After saving, the status line says how many widgets were left out, when there are any. Related: T-0033, which marks wrong colours and zones before saving; the two should look the same.

## Context

_What the builder needs to know: how the affected part works today, decisions already taken,
things that were tried. Name the files to read in `context:` above; they must fit the tier._

## Scope

_What belongs to this ticket, and what explicitly does not._

## Acceptance criteria

- [ ] _An observable result_

## Verification

_How it is checked: commands, what to look at. After the work: what was actually run and what
could not be verified (for example anything that needs the real display)._

## Device check

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py device T-0055 pending_

## Log

## Result

