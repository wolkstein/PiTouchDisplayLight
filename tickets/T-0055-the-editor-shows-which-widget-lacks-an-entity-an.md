---
id: T-0055
title: The editor shows which widget lacks an entity and is not saved
type: feature
state: in_progress
tier: standard
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, pi_touch_display_light/web/editor.html, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, pi_touch_display_light/config.yaml, pi_touch_display_light/src/ptdl.h, docs/development/building.md]
commits: []
device_check: pending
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

- [ ] A widget of each type that needs an entity, and a footer button, show mark and line while the entity is empty, and lose them when it is filled
- [ ] `energy` shows its line; `places` shows no mark
- [ ] Saving with one unfinished widget and one unfinished button saves the rest and reports both in the warning colour; saving a complete layout reports "Saved ..." as before
- [ ] The rule for "needs an entity" exists once in the script
- [ ] `python3 tools/check.py` passes
- [ ] `DOCS.md`, `CHANGELOG.md` and version 0.6.2 are in the same change

## Verification

_To be filled in after the work. Say how the page was tried: the check only parses the script. If you run the page (for example in jsdom against the app, outside the repository), say what you did and saw; nothing of that setup goes into the repository. Say plainly that no real browser was used if that is so._

## Device check

- [ ] In the editor a new widget shows the orange mark and line until an entity is chosen; typing in the field is not disturbed
- [ ] Saving with an unfinished widget shows the warning in the status line, scrolls to the field, and the other widgets are on the panel
- [ ] A new footer button behaves the same
- [ ] The energy widget shows its line; a complete layout saves with the usual message

## Log

- 2026-12-30 planner-fable: device check none -> pending. The editor in a real browser is only seen on the device
- 2026-12-30 wolkstein: draft -> ready. Decided with the maintainer; texts written out
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0055

## Result

