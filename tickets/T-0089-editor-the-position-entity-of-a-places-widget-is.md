---
id: T-0089
title: Editor: the position entity of a places widget is lost on saving, and two more faults
type: bug
state: done
tier: standard
review: independent
created: 2027-01-01
updated: 2027-01-01
depends: [T-0088]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/web/editor.html, pi_touch_display_light/src/config.c, pi_touch_display_light/src/ptdl.h, tools/check/editor.js, pi_touch_display_light/DOCS.md]
commits: [7d34432]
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

- [x] A places widget with a position entity keeps it through save and load, shown by the editor check
- [x] With `api/config` failing, the editor shows the error and does not save
- [x] A layout with a tab name of 40 characters, with umlauts, gives one tab with its widgets
- [x] `python3 tools/check.py` passes

## Verification

The editor check with the new case; a render of a layout with the long tab name; for 2, the
editor check with a failing answer, or say how it was tried.

Done by the builder, from the root of the repository. `3876adb` is the state before the change.

1. Editor check (all of 1, 2 and the editor part of 3), against the new and the old editor:

   ```
   S=$(mktemp -d); git show 3876adb:pi_touch_display_light/web/editor.html > $S/old.html
   for f in $PWD/pi_touch_display_light/web/editor.html $S/old.html; do
     docker run --rm --network none -v $PWD/tools/check/editor.js:/editor.js:ro -v $f:/editor.html:ro \
       node:22-alpine node /editor.js /editor.html; echo "exit $?"; done
   ```

   Seen: new editor no output, exit 0. Old editor exit 1 with, among others,
   `places loaded, saved: got undefined, expected "device_tracker.mock"`;
   `first load fails, nothing sent: got {"language":"en","tabs":[],"widgets":[],"footer":[]}, expected undefined`;
   and for the typed 40 character tab name the whole name kept where 31 bytes are expected.
   The failing answers tried: the request fails, status 500, a body that is not JSON; at the first
   load and at "Discard" after a good load.

2. Render of a tab name of 40 characters whose "ö" lies across the 31-byte limit:

   ```
   S=$(mktemp -d); N="Übersicht Küche, Bad, Außenöfen und Büro"
   W() { echo "{\"tab\":\"$1\",\"type\":\"$2\",\"entity\":\"$3\",\"name\":\"$4\"}"; }
   echo "{\"language\":\"de\",\"tabs\":[\"$N\",\"Zwei\"],\"widgets\":[$(W "$N" value sensor.mock_level Eins),$(W "$N" value sensor.mock_level Zwei),$(W "$N" switch switch.mock_pump Drei),$(W Zwei value sensor.mock_level Vier)]}" > $S/long.json
   docker build -q -t pi-touch-display-light:dev pi_touch_display_light
   docker run --rm -e TZ=Europe/Berlin -v "$S:/out" pi-touch-display-light:dev \
     pi-touch-display-light --snapshot /out/panel.png --options /out/long.json --demo --tab 0
   ```

   Seen with the code of `3876adb`: `Layout: 5 tab(s), 4 widget(s)`, the selected tab empty, three
   more tabs of the same cut name. With the change: `Layout: 2 tab(s), 4 widget(s)`, "Eins", "Zwei"
   and "Drei" on the first tab, its name ending after "Außen" (looked at both pictures). The tab
   button is narrower than a name of that length, so the label is clipped at both ends; that is
   not changed here.

3. `python3 tools/check.py`: all steps PASS (17 pictures, 70 of 70 touch cases, executable
   895 of 1010 KiB).

4. After the independent review (`9d19f0c` is the state it read). Its four points have cases in
   `tools/check/editor.js`: no "change" rewriting while typing, answers `{}`, `null` and
   `widgets` that is no list, Save while loading (also a save that ends during a load, and two
   loads), and a change of type to and from places. Against the new editor: no output, exit 0.
   Against `9d19f0c` the check needs a `setSelectionRange() {}` in its `Element` for the old
   input handler:

   ```
   S=$(mktemp -d); git show 9d19f0c:pi_touch_display_light/web/editor.html > $S/old.html
   sed 's/^  scrollIntoView() {}$/&\n  setSelectionRange() {}/' tools/check/editor.js > $S/editor.js
   docker run --rm --network none -v $S/editor.js:/editor.js:ro -v $S/old.html:/editor.html:ro \
     node:22-alpine node /editor.js /editor.html; echo "exit $?"
   ```

   Seen: exit 1, among others `load fails, "{}", nothing sent: got {"language":"en","tabs":[],...`,
   `loading, save disabled: got false, expected true` and
   `value to places, saved: got ["sensor.a"], expected [null]`.

   In `config.c`, `ptdl_config_reload_panel` replaces a missing or empty `widgets`, from the app
   options or the saved file, by the default weather widget: a real layout always has the list.

5. The tab name in real browsers (Playwright 1.50: WebKit 18.2, Chromium 133, Firefox 134): the
   40 character name typed with `keyboard.type`, then the field left and Save clicked. The script
   `tabname.js` (it serves the editor and records the POST) is not part of the repository; the
   builder left it in its scratchpad, folder `t0089/browser`. To repeat, from that folder:

   ```
   I=mcr.microsoft.com/playwright:v1.50.0-noble
   docker run --rm -u $(id -u):$(id -g) -e HOME=/tmp -v $PWD:/b -w /b $I npm install --no-save playwright@1.50.0
   docker run --rm --network none -v $PWD:/b -w /b $I node tabname.js /b/after.html   # a copy of editor.html
   ```

   Before (`9d19f0c`), WebKit: field shows the cut name, status "Saved.", POST tabs `["A"]`.
   Chromium and Firefox posted the cut name. After, field left by the Tab key: all three show
   "Unsaved changes" and post `["Übersicht Küche, Bad, Außen"]`. After, Save clicked while the
   field still has focus: Chromium and Firefox post the cut name; WebKit posts nothing at this
   first click and shows "Unsaved changes".

   That last case is older than this ticket: with the editor of `3876adb` and the name "Kurz",
   WebKit loses the first click on Save too, and posts at the second. `render()` sets the text of
   the Save button between mouse-down and mouse-up; in a copy that sets it only when it differs,
   the first click posts. Not changed here.

Not verified: Safari itself, the Home Assistant app on iOS and the editor inside Home Assistant;
typing with a phone keyboard; anything on the device.

Behaviour to note:

- Names that agree in their first 31 bytes are now one tab in the app. The editor does not accept
  such a second name by renaming; a layout that already has two is left as it is.
- A longer name already in a layout is shown and saved unchanged until it is edited.
- A change of a widget's type to or from places clears its entity.
- What is typed while "Discard" is loading is dropped when the answer arrives (planned for T-0091).

## Functional test

- [ ] In the editor: a places widget with "Position from" set keeps the entity after saving and loading the page again
- [ ] In the editor: with the app stopped, "Discard" shows that the layout could not be loaded and "Save and show" cannot be pressed; with the app running again, "Discard" brings the form back
- [ ] In the editor: a tab name longer than 31 bytes (31 letters, fewer with umlauts) is shown cut after leaving its field, and is saved so; on an iPhone or in Safari too, if one is at hand

## Review

Independent review by the `ticket-reviewer` agent on 2027-01-01 of the first commit, with the ticket
and the change and without the planner's opinion. Verdict: return to the builder. It ran
`python3 tools/check.py` (all PASS), the editor check against the old and the new editor, renders
of five layouts with long tab names, and the editor in WebKit, Chromium and Firefox with real key
events (Playwright).

Its findings and what the planner decided:

1. Medium, new with the change: in WebKit a tab name that was cut while typing was shown cut but
   never renamed, and "Saved" was reported. Returned; the name is now cut when the field is left.
2. Low: an answer that is JSON but no layout (`200 {}`, which the app sends when it cannot build
   the layout) counted as loaded. Returned and fixed here, as part of the ticket's second fault.
3. Low, older: Save stayed enabled while "Discard" was loading. Returned and fixed here. What is
   typed during a load is still dropped when it ends: T-0091.
4. Low: a widget changed to places kept its old entity as the source of the position. Decided: a
   change of type to or from places clears the entity. Fixed here.
5. Cosmetic: the cut while typing could skip a character. Gone with 1.

The planner read the second commit and ran `python3 tools/check.py` on it (all nine steps PASS,
touch 70 of 70). The builder showed each of the four points failing before and passing after, point
1 in the three browser engines. The second commit was not given to the reviewer again: it does
what the findings asked and no more. Accepted.

Left open, older than this ticket and found by the builder: in WebKit the first click on Save is
lost while a field with unsaved typing has the focus; the second click saves, and nothing is
reported as saved that was not. T-0091.

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0089
- 2027-01-01 ticket-builder: in_progress -> review. the three editor faults fixed; editor check extended, render and check.py pass
- 2027-01-01 ticket-builder: review -> in_progress. returned after the independent review
- 2027-01-01 ticket-builder: four points from the independent review fixed: tab name cut on "change" only (WebKit), an answer without widgets is not loaded, no save while loading, a type change to or from places clears the entity. Open, older than this ticket: WebKit loses the first click on Save when a field with unsaved typing has focus.
- 2027-01-01 ticket-builder: in_progress -> review. review points fixed
- 2027-01-01 wolkstein: finished ticket/T-0089 at e71084624e0b59863b0f6ee362c232705c18375c
- 2027-01-01 planner-fable: review -> done

## Result

The three faults are fixed, and three more that the independent review found on the way. Shown
by new cases of the editor check, each failing with the old editor; by renders of layouts with
long tab names; and for the tab name by real key events in WebKit, Chromium and Firefox. The
browser scripts are outside the repository (a copy in `/home/wolke/ptdl-harness/editor-browser/`).
Not tried: Safari itself, the Home Assistant app on iOS, the editor inside Home Assistant.
