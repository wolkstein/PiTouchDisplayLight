---
id: T-0040
title: Weather widget shows no place name on the device
type: docs
state: done
tier: small
created: 2026-12-28
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/builder.md, pi_touch_display_light/DOCS.md, pi_touch_display_light/web/editor.html, pi_touch_display_light/CHANGELOG.md]
commits: [f5a58bd]
functional_test: confirmed
---

## Goal

Find out, with evidence, why a weather widget with `location` set shows no place name on the device, and fix it. The functional test of T-0006 failed on 28 December 2026.

## Context

What the code does today, read on 28 December 2026 and not yet contradicted by anything:

- `config.c` copies the option `location` into the widget; `register_entities` in `ha.c` subscribes to that entity as to any other.
- `weather_update` in `ui_weather.c` shows the state of that entity. It shows nothing when `is_unavailable` holds: the entity is not in the table, has had no state yet, or its state is `unavailable` or `unknown`.
- The large widget has its own label for the place; the compact one appends it to the date line.
- With demo data (`--snapshot` with demo) the name is drawn, so the drawing itself works.

Not known yet, to be asked of the maintainer before anything is changed: which kind of entity is configured (its domain, not its name), what state Home Assistant shows for it under Developer tools, whether the large or the compact widget is used, and the line `watching N entities` of the log. Possible causes that nobody has shown: the entity has state `unknown`, the entity id does not exist, the entity table is full (`PTDL_MAX_ENTITIES`), the name sits in an attribute and not in the state.

The running app does not log entity states; `State: id = state` is only printed in snapshot mode.

### Cause, 28 December 2026

The maintainer's answer: the field `location` of the weather widget is empty. With an empty field the widget shows no name; that is what the code does and what T-0006 asked for. So there is no fault in the app.

The expectation behind it: Home Assistant's own location is kept up to date from a GNSS receiver by an automation, and the widget was expected to take the place from there when the field is empty. Home Assistant's location (`zone.home`) holds latitude and longitude, not a name. Turning a position into a name needs a reverse geocoding service, and the app must not send the position anywhere on its own (D-016). Today the name can only come from an entity that some integration in Home Assistant fills, and that integration sends the position to its service.

What is open is a decision of the maintainer, not a fix: document only, or let the app find the name itself, opt-in, with the rounded position (as the places widget does, D-017).

### Decision of the maintainer, 29 December 2026

Document only. The app does not look up the name itself: Home Assistant is the place for that, and the app should not repeat what is covered there.

## Scope

Text only, three places. No change to how the app works.

1. `pi_touch_display_light/DOCS.md`, the list item that begins with "`location` (weather widgets):". Replace it with:

   ```
   - `location` (weather widgets): an entity whose state is shown as the name of the place. If it
     is left empty, no place name is shown: the location of Home Assistant holds coordinates, not a
     name, and the app does not send the position anywhere to look one up. The name has to come
     from Home Assistant, for example from a sensor that an integration fills with a
     reverse-geocoded address. Such an integration sends the position to its service; which one to
     trust is your choice.
   ```

2. `pi_touch_display_light/web/editor.html`, the two label texts of the field: `location:"Place name from entity"` becomes `location:"Place name from entity (empty: no place name)"`, and `location:"Ortsname aus Entität"` becomes `location:"Ortsname aus Entität (leer: kein Ortsname)"`.

3. `pi_touch_display_light/CHANGELOG.md`: add one line at the end of the list under `## 0.5.4`: "The documentation and the editor say that a weather widget shows a place name only when `location` names an entity." Do not bump the version: 0.5.4 is not published yet, and this goes out with it (decision of the planner).

Not in scope: any change to C code; naming or recommending a particular geocoding service; looking up place names in the app.

## Acceptance criteria

- [x] The cause is shown by evidence and written into this ticket
- [x] `DOCS.md` says that an empty `location` means no place name, and where a name has to come from
- [x] The editor's label of the field says so in English and in German
- [x] Changelog line under 0.5.4; version unchanged
- [x] `python3 tools/check.py` passes

## Verification

Ran in the worktree:

- `python3 tools/check.py` after the three edits: exit 0; budgets, mock test, YAML files (5), editor script and tickets all PASS.
- `python3 tools/tickets.py check` before the ticket was set to review: `42 ticket(s), 5 session(s), 0 problem(s)`.
- `git diff`: three files, 9 insertions, 4 deletions. `DOCS.md` list item replaced as the ticket states; `web/editor.html` lines 51 and 59 get the two label texts; `CHANGELOG.md` gets one line at the end of `## 0.5.4`. Version in `config.yaml` and `ptdl.h` not touched.

Not verified: the rendered editor label in a browser, and the DOCS text on the device. The change is text only, so the functional test is reading the label in the editor.

## Functional test

- [x] In the editor, the `location` field of a weather widget shows the label "Place name from entity (empty: no place name)" (English) or "Ortsname aus Entität (leer: kein Ortsname)" (German).

## Log

- 2026-12-28 wolkstein: Cause named by the maintainer: the field location is empty, so no name is shown, as designed. Open: whether the docs say so, or the app gets an opt-in way to find the name
- 2026-12-29 wolkstein: draft -> ready. Cause known, the maintainer chose to document it; scope rewritten as a text change
- 2026-12-29 wolkstein: ready -> in_progress. Branch ticket/T-0040
- 2026-12-29 ticket-builder-small: functional test none -> pending
- 2026-12-29 ticket-builder-small: in_progress -> review. Text only: DOCS.md, editor label (EN/DE), changelog line under 0.5.4; check.py passes
- 2026-12-29 wolkstein: finished ticket/T-0040 at b4e10e5607005a84c5c1a5280918984074712f45
- 2026-12-29 planner-fable: review -> done. Reviewed by the planner, see Result
- 2026-12-30 maintainer: functional test, ticked item(s) 1. ticked on GitHub
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

No fault in the app: the `location` field was empty. `DOCS.md` and the editor's label now say that an empty field shows no place name and that the name has to come from an entity of Home Assistant. Part of version 0.5.4. The app does not look up names itself (decision of the maintainer, 29 December 2026).

Review by the planner: the diff was read, it is exactly the three texts of the Scope, and `python3 tools/check.py` passed in the working tree. The editor label was not looked at in a browser; that is the functional test.
