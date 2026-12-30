---
id: T-0055
title: The editor shows which widget lacks an entity and is not saved
type: feature
state: done
tier: standard
created: 2026-12-30
updated: 2026-12-31
depends: []
context: [docs/PROJECT.md, pi_touch_display_light/web/editor.html, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, pi_touch_display_light/config.yaml, pi_touch_display_light/src/ptdl.h, docs/development/building.md]
commits: [9327301]
functional_test: confirmed
---

## Goal

When the layout is saved, the editor leaves out every widget and every footer button that has no entity and says nothing: the status says "Saved", and the widget is missing on the panel and, after a reload, in the editor. The maintainer lost an `aferiy_p280` widget that way on 29 December 2026. The user must see at the field which widget still needs an entity, and be told at saving when something was left out all the same.

## Context

- `save()` in `web/editor.html` builds the layout with `cfg.widgets.filter(w => w.type === "energy" || w.type === "places" || w.entity)` and `cfg.footer.filter(b => b.entity)`. What is filtered out stays in the editor's `cfg` until the page is loaded again.
- Which widgets need an entity: all types except `energy` (reads the energy dashboard of Home Assistant, has no fields) and `places` (its field is labelled "Position from (empty: zone.home, the location of Home Assistant)"). Every footer button needs one. A weather widget needs its weather entity; only `location` is optional.
- `widgetFields(w, footer)` draws the fields of a widget or a footer button; `entityInput` makes the entity field; `status(text, bad)` writes the line in the bar at the bottom, `bad` in the warning colour; `.hint` is the style of small grey notes. Texts are in the table `T` for `en` and `de`.
- Decided with the maintainer on 30 December 2026: inform at the place in the form, briefly and without a dialog, and do not bury the user in notes; the message at saving is the second net for what was overlooked, because the list of widgets gets long and one has to scroll. Saving is not refused: someone rearranging a layout must be able to save the rest while one widget is unfinished.
- T-0033 (draft) will mark wrong colours and zones before saving. It should be able to use the same look; keep the mark general (a class for a field that needs attention), not named after entities.

## Scope

1. One function says whether a widget or footer button lacks a required entity (the rule of Context); `save()` uses it for its filters, so the rule exists once.
2. At the field: while a required entity is empty, the entity field has an orange border (`#f08c2e`, as a class) and directly below it one line in the same colour:
   - widget, en: `Choose an entity, otherwise this widget is not saved.`
   - widget, de: `Entität wählen, sonst wird dieses Widget nicht gespeichert.`
   - footer button, en: `Choose an entity, otherwise this button is not saved.`
   - footer button, de: `Entität wählen, sonst wird diese Taste nicht gespeichert.`

   Mark and line go away as soon as the field holds something, and come back when it is emptied, without the page jumping and without the field losing the focus while one types. A newly added widget shows them from the start.
3. For `energy`, which has no fields, one grey line in place of the fields: `Needs no entity: reads the energy dashboard of Home Assistant.` / `Braucht keine Entität: liest das Energie-Dashboard von Home Assistant.` Nothing new for `places`; its label says it already.
4. At saving: when the save succeeded and something was left out, the status line says so in the warning colour, and the first marked field is scrolled into view:
   - en: `Saved, but left out because the entity is missing: N widget(s), M button(s).`
   - de: `Gespeichert, aber ohne Entität weggelassen: N Widget(s), M Taste(n).`

   Name only the kinds that occur (no "0 buttons"), and use singular and plural properly instead of the brackets. When nothing was left out the line is the usual "Saved ...".
5. `DOCS.md`, where the editor is described: two sentences on this (which widgets need no entity, and that the editor marks the others and says at saving what it left out). `CHANGELOG.md`: section `## 0.6.2` with one line. Version 0.6.2 in `config.yaml` and `src/ptdl.h`, and in the heading of the state section of `docs/PROJECT.md` (keep its date if it is today's).

Not in scope: refusing to save; checking whether an entity exists or fits the widget; colours and zones (T-0033); any change to the app's C code apart from the version.

## Acceptance criteria

- [x] A widget of each type that needs an entity, and a footer button, show mark and line while the entity is empty, and lose them when it is filled
- [x] `energy` shows its line; `places` shows no mark
- [x] Saving with one unfinished widget and one unfinished button saves the rest and reports both in the warning colour; saving a complete layout reports "Saved ..." as before
- [x] The rule for "needs an entity" exists once in the script
- [x] `python3 tools/check.py` passes
- [x] `DOCS.md`, `CHANGELOG.md` and version 0.6.2 are in the same change

## Verification

- `python3 tools/check.py`: all steps PASS (build, render with 15 pictures, budgets, mock test, YAML
  files, editor script, tickets).
- The page was tried in jsdom (Node 22 in a container, set up outside the repository), loaded from the
  app's own editor server and connected to `tools/mock_ha.py`; saving went to the app, which wrote its
  panel file and rebuilt the layout. In both languages:
  - One new widget of each of the ten types and one footer button: mark and line at all types with an
    entity and at the button; none at `energy` (shows its line) and `places`.
  - Typing into each marked field removed mark and line, emptying it (or leaving only white space)
    brought them back; the input element stayed the same one and kept the focus.
  - Saving with one value widget and one button unfinished sent the other 9 widgets and reported
    "1 widget, 1 button" in the warning colour (class `bad`); "2 widgets, 2 buttons" and
    "2 buttons" alone were reported likewise. `scrollIntoView` was called on the first marked field.
  - Saving the complete layout reported "Saved. ..." as before, with no mark left and no scrolling.
- Not tried in a real browser: how the border, the line and the focus outline look, whether the page
  stays still while typing, and the actual scrolling (jsdom has no layout; `scrollIntoView` was
  replaced by a recorder). Not tried inside Home Assistant or on the device.

While an empty marked field has the focus, its focus outline is orange too, as the usual blue outline
would cover the border.

## Functional test

- [x] In the editor a new widget shows the orange mark and line until an entity is chosen; typing in the field is not disturbed
- [x] Saving with an unfinished widget shows the warning in the status line, scrolls to the field, and the other widgets are on the panel
- [x] A new footer button behaves the same
- [x] In the editor a new widget of type energy shows the grey line `Needs no entity: reads the energy dashboard of Home Assistant.` in place of entity fields, and no orange mark. A layout in which every widget and footer button has its entity saves with the usual message, without a warning

## Log

- 2026-12-30 planner-fable: functional test none -> pending. The editor in a real browser is only seen on the device
- 2026-12-30 wolkstein: draft -> ready. Decided with the maintainer; texts written out
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0055
- 2026-12-30 ticket-builder: in_progress -> review. Editor marks missing entities and reports what was left out; 0.6.2
- 2026-12-30 wolkstein: finished ticket/T-0055 at 3e7d8b2d6ff162a60509260374715b67d5ff4467
- 2026-12-30 planner-fable: review -> done. Reviewed by the planner, see Result
- 2026-12-30 maintainer: functional test, ticked item(s) 1, 2, 3. ticked on GitHub
- 2026-12-31 maintainer: functional test, ticked item(s) 4. A new energy widget shows the grey line in German and no mark; saving works without a warning.
- 2026-12-31 maintainer: functional test pending -> confirmed

## Result

The editor marks an empty required entity field with an orange border and a line below it, for widgets and footer buttons; the energy widget says that it needs no entity; after a save that left something out, the status line says how many widgets and buttons, and the first marked field is scrolled into view. One rule, `lacksEntity`, serves the form and the save. The mark is general (`attention`), for T-0033 to use. Version 0.6.2.

Review by the planner: the diff was read and does what the Scope says; the orange focus outline the builder added is within its sense. `python3 tools/check.py --quick` passed in the working tree (the builder ran the full check). Not verified: anything in a real browser; the builder ran the page in jsdom against the app and the mock. See Functional test.

Follow-up: T-0056, after a save that left something out the editor no longer counts as changed, so leaving the page gives no warning.
