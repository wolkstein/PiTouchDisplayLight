---
id: T-0054
title: The power bank widget says in the editor what the chosen entity stands for
type: docs
state: done
tier: small
created: 2026-12-29
updated: 2026-12-30
depends: []
context: [pi_touch_display_light/web/editor.html, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, docs/PROJECT.md, pi_touch_display_light/config.yaml, pi_touch_display_light/src/ptdl.h]
commits: [c909756]
functional_test: confirmed
---

## Goal

The texts of the `aferiy_p280` widget in the editor and in `DOCS.md` say that the chosen entity stands for the whole power bank and that expansion batteries appear on their own. Today the field is labelled "Battery level of the power bank"; the maintainer read that on 29 December 2026 as "choose the first battery", which suggests that a second battery needs a second widget, and chose nothing at first.

## Context

How it works (T-0039): the user chooses the entity whose id ends in `_battery`. The widget takes the rest of the id as the name of the device and finds all other values by their names. An expansion battery is shown when the integration reports it as connected; nothing has to be chosen for it. A second widget is for a second main unit only.

The texts are in `web/editor.html` in the table `INTEGRATIONS`, entry `aferiy_p280`, keys `entity` and `note` for `en` and `de`, and in `DOCS.md` in the section "AFERIY P280 power bank", item `entity`.

That the editor leaves out a widget without an entity and does not say so is a ticket of its own (T-0055); nothing of it belongs here.

## Scope

1. `web/editor.html`, `INTEGRATIONS.aferiy_p280`, replace the four texts:
   - `en.entity`: `Power bank (choose its battery level)`
   - `en.note`: `Needs the ESPHome integration of the AFERIY P280. Choose the entity that ends in _battery: it stands for the whole power bank. The widget finds all other values by their names and shows expansion batteries by itself when they are connected. A second widget is only for a second power bank. DOCS.md says more.`
   - `de.entity`: `Powerbank (ihren Akkustand wählen)`
   - `de.note`: `Braucht die ESPHome-Integration der AFERIY P280. Die Entität wählen, die auf _battery endet: Sie steht für die ganze Powerbank. Alle anderen Werte findet das Widget über ihre Namen, und Zusatzakkus zeigt es von selbst, sobald sie angeschlossen sind. Ein zweites Widget ist nur für eine zweite Powerbank nötig. Mehr dazu in DOCS.md.`
2. `DOCS.md`, item `entity` of that section: replace it by

   ```
   - `entity`: the battery level of the power bank, whose id ends in `_battery`. It stands for the whole
     power bank: the widget finds all other values by their names, which begin the same and end
     differently. Expansion batteries are shown by themselves when they are connected; nothing is chosen
     for them, and a second widget is only for a second power bank. Without an entity the editor does
     not save the widget; with any other entity the widget shows only a line that says which one to
     choose.
   ```
3. `CHANGELOG.md`: a new section `## 0.6.1` above 0.6.0 with one line: the editor and the documentation say that the entity chosen for the AFERIY P280 widget stands for the whole power bank and that expansion batteries are shown by themselves. Version 0.6.1 in `config.yaml` and in `src/ptdl.h`, and in the heading of the state section of `docs/PROJECT.md` ("version 0.6.1, 30 December 2026").

Nothing else: no change to how the editor saves, no change to the widget.

## Acceptance criteria

- [x] The four texts in the editor and the item in `DOCS.md` are as written above
- [x] Changelog line and version 0.6.1 in `config.yaml`, `ptdl.h` and `docs/PROJECT.md`
- [x] `python3 tools/check.py` passes

## Verification

- Edited the four texts in `web/editor.html` (`INTEGRATIONS.aferiy_p280`, `en` and `de`), the `entity`
  item in `DOCS.md`, added the `## 0.6.1` changelog section, and set 0.6.1 in `config.yaml`,
  `src/ptdl.h` and the state heading of `docs/PROJECT.md`. Copied the texts from the ticket.
- Checked the DOCS.md claim "with any other entity it shows only a line" against
  `src/integrations/aferiy_p280/ui_aferiy_p280.c`: a chosen id not ending in `_battery` gets the
  "Choose the battery level" line. Consistent.
- `python3 tools/check.py` (run with the ticket in `in_progress`): PASS build, render (15 pictures),
  budgets (executable 895 of 1010 KiB, image 19183 of 22000 KiB, peak memory 13696 of 16000 KiB),
  mock test, YAML files, editor script, tickets. Exit 0. The texts are JavaScript strings, so the
  pictures are unchanged and the editor script step checks the syntax only.
- Not verified: the editor showing the new labels and notes in a browser. No display or Home
  Assistant here; see the functional test.

## Functional test

- [x] The editor shows the new label and note for the power bank widget, in the language of the panel

## Log

- 2026-12-30 planner-fable: functional test none -> pending. The editor texts are seen on the device
- 2026-12-30 wolkstein: draft -> ready. Texts written out by the planner
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0054
- 2026-12-30 ticket-builder-small: functional test pending -> pending
- 2026-12-30 ticket-builder-small: in_progress -> review. Four editor texts, DOCS.md entity item, changelog 0.6.1 and version 0.6.1 in config.yaml, ptdl.h, PROJECT.md; check.py passes
- 2026-12-30 wolkstein: finished ticket/T-0054 at 1b9f41c6ab1152054ab2bbaa2b0e8cb91a5271d2
- 2026-12-30 planner-fable: review -> done. Reviewed by the planner, see Result
- 2026-12-30 maintainer: functional test, ticked item(s) 1. ticked on GitHub
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

The label and the note of the `aferiy_p280` widget in the editor, in English and German, and the item in `DOCS.md` say that the chosen entity stands for the whole power bank and that expansion batteries are shown by themselves. Version 0.6.1.

Review by the planner: the diff holds the texts of the Scope and the version, nothing else; `python3 tools/check.py --quick` passed in the working tree (the builder ran the full check twice). Not verified: the texts in the editor on the device, see Functional test. That the editor leaves out a widget without an entity is T-0055.
