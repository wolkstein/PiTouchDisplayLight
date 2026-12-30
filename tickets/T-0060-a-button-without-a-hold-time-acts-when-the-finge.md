---
id: T-0060
title: A button without a hold time acts when the finger slides off it before lifting
type: bug
state: draft
tier: small
created: 2026-12-30
updated: 2026-12-30
depends: []
context: []
commits: []
---

## Goal

Found while T-0057 was built (30 December 2026) and confirmed there in a run with scripted touches: a switch or footer button without a hold time still acts when the finger is put on it, slides off it and is lifted outside. That is the default of LVGL (`LV_OBJ_FLAG_PRESS_LOCK`: the press stays with the object, and the release counts as a click). Buttons with a hold time had the flag removed in T-0057. For a panel that switches real loads, a finger that leaves the button should probably cancel on every button. To decide with the maintainer; if yes, the change is small (`switch_build` in `ui_switch.c`), and the pressed look then ends when the finger leaves.

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] A button without a hold time acts when the finger slides off it before lifting

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

- 2026-12-30 planner-fable: From the builder of T-0050: on a tab a slide off a button is also a scroll and cancels by that alone, so this mostly concerns footer buttons; the touch case "slide off: a button without a hold time still acts" documents today's behaviour and has to change with it

## Result

