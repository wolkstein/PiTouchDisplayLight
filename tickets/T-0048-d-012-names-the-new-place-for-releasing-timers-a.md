---
id: T-0048
title: D-012 names the new place for releasing timers, and config.c counts the widget types itself
type: chore
state: draft
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: []
commits: []
---

## Goal

Two leftovers noticed by the builder of T-0032 (29 December 2026). First: D-012 in `docs/development/decisions.md` says that a widget releases what it owns in `ptdl_ui_destroy`; since T-0032 it does so in the `destroy` of its record, which `ptdl_ui_destroy` calls. Second: `config.c` (around line 105) loops over the widget types with a fixed `9`; whoever adds a type has to change that number or the new type is refused as unknown. Take the count from the table of names with `sizeof`, and name the place in the steps for adding a widget in `docs/development/architecture.md` if it still needs a manual step. To be done before the first new widget type (T-0039).

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] D-012 names the new place for releasing timers, and config.c counts the widget types itself

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

## Result

