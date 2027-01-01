---
id: T-0089
title: Editor: the position entity of a places widget is lost on saving, and two more faults
type: bug
state: in_progress
tier: standard
review: independent
created: 2027-01-01
updated: 2027-01-01
depends: [T-0088]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/web/editor.html, pi_touch_display_light/src/config.c, pi_touch_display_light/src/ptdl.h, tools/check/editor.js, pi_touch_display_light/DOCS.md]
commits: []
functional_test: pending
---

## Goal

Three faults around the editor, found by a read of the code (T-0082), each of which changes a
layout without the user being told:

1. A places widget's "Position from" entity is dropped when the layout is saved; the widget then
   works from the location of Home Assistant.
2. When the editor cannot load the layout, it shows an empty layout without an error; saving then
   overwrites the real one.
3. A tab name of 32 bytes or more makes one tab per widget.

## Context

- 1, traced: the field `geo` of a places widget stores under the key `entity`
  (`entityInput(w, "entity", "geo")`). `stored()` keeps only `["tab","type", ...fieldsOf(type)]`,
  for places `tab, type, geo, color`, and deletes `entity`. `config.c` then takes `zone.home`. The
  editor says "Saved" and shows the value until the page is loaded again. No other type is
  affected; `tools/check/editor.js` has no case for places.
- 2, traced: in the function that loads, `catch (e) { status(String(e), true); } render();`, and
  `render()` ends with `status()`, which replaces the error. `cfg` stays the empty default.
  Triggered by a failed `GET api/config`, for example while the app restarts. "Discard" takes the
  same path.
- 3, traced: `tab_index` in `config.c` stores a name cut to 31 bytes (`tabs[8][32]` in `ptdl.h`) and
  compares each widget's full name with the cut one. It never matches, so every widget makes
  another tab of the same cut name; after 8 tabs the rest land on the first. The editor sets no
  limit on the name. The cut can fall inside a UTF-8 character.
- Values the editor accepts and `config.c` changes in silence are a draft of their own (T-0091);
  not here.

## Scope

1. The entity of a places widget is saved and loaded; a case in `tools/check/editor.js`.
2. A layout that could not be loaded is shown as that: the error stays visible, and saving is not
   possible until a load has worked.
3. A tab name is compared the way it is stored, cut at a character boundary, and the editor does
   not take a longer one than the app keeps.
4. A line each under 0.7.6 in `CHANGELOG.md`; no new version. `DOCS.md` if it states a length.

## Acceptance criteria

- [ ] A places widget with a position entity keeps it through save and load, shown by the editor check
- [ ] With `api/config` failing, the editor shows the error and does not save
- [ ] A layout with a tab name of 40 characters, with umlauts, gives one tab with its widgets
- [ ] `python3 tools/check.py` passes

## Verification

The editor check with the new case; a render of a layout with the long tab name; for 2, the
editor check with a failing answer, or say how it was tried.

## Functional test

- [ ] In the editor: a places widget with "Position from" set keeps the entity after saving and loading the page again

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0089

## Result
