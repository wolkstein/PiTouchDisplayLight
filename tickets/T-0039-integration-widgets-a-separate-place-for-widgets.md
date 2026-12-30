---
id: T-0039
title: Integration widgets get a place of their own, with the AFERIY P280 power bank as the first
type: feature
state: done
tier: complex
created: 2026-12-28
updated: 2026-12-30
depends: [T-0032, T-0048]
context: [docs/development/architecture.md, docs/development/decisions.md, docs/development/building.md, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/src/ui_common.h, pi_touch_display_light/src/ui.c, pi_touch_display_light/src/ui_bar.c, pi_touch_display_light/src/ui_energy.c, pi_touch_display_light/src/ha.c, pi_touch_display_light/src/config.c, pi_touch_display_light/CMakeLists.txt, pi_touch_display_light/web/editor.html, pi_touch_display_light/DOCS.md, tools/check.py, tools/check/layouts/english.json, tools/check/layouts/german.json, tools/mock_ha.py, tools/test_app.py]
commits: [2746dc4]
functional_test: pending
---

## Goal

The widgets so far are general: they show any entity of a kind. The maintainer wants a second family, decided on 28 December 2026: integration widgets, built for one device or integration. They are wanted, but they must not be mixed with the standard widgets, because they only work when Home Assistant is set up in a certain way. This ticket gives them their own place in the code, in the editor and in the documentation, and builds the first one: a compact widget for the AFERIY P280 power bank connected through ESPHome. It frees the user from collecting a dozen sensors and from the misleading names of that integration.

## Context

Since T-0032 a widget is two files with a record (`wdef_t` in `ui_common.h`) and one line in the table `defs` of `ui.c`; `docs/development/architecture.md` has the steps. Since T-0048 `config.c` counts `types[]` itself.

What the standard widgets cannot do, and this widget needs:

- A widget has one entity (`w->entity`, the weather widget also `w->location`). `register_entities` in `ha.c` subscribes exactly these, and `ptdl_ui_entity_changed` in `ui.c` updates a widget only when one of the two changes. The power bank widget reads twelve entities.
- `ptdl_ha_demo` in `ha.c` gives every widget's entity a demo value by widget type; the pictures of the check are made with `--demo`.
- `PTDL_MAX_ENTITIES` is 64 for the whole layout.

What the integration's values mean, observed on the maintainer's power bank on 29 December 2026 with AC input and loads on both outputs (no values or names of that installation are kept here):

- All entities of the device share one prefix, the device name ESPHome puts in front. The endings are: `_battery` (%), `_battery_s1` and `_battery_s2` (%, expansion batteries, `unknown` when none is connected), `_total_input_power`, `_dc_input_power`, `_ac_input_power`, `_output_power`, `_total_output_power` (all W), `_remaining_minutes` (min), `_time_to_full_charge` (min), all in the domain `sensor`; and in the domain `binary_sensor` `_connected_s1` and `_connected_s2` (`on` when that expansion battery is connected; `off` on the maintainer's device, which has none).
- "Total Output" is the AC output only. "Output" is everything, DC and AC. So DC output = "Output" minus "Total Output"; this matched the DC loads at two load states.
- "AC Input Power" is not what is drawn from the mains but only the part that charges the battery: it equalled total input minus AC output, because AC loads are passed through. What comes from the mains is total input minus DC input.
- The remaining time is 0 while charging, and the time to full is above 0 only then.
- For a few seconds after the mains come on the values do not fit together. The widget shows what arrives and does not smooth.
- Not observed: any DC input. Whether "AC Input Power" still shows only the AC part of the charging when solar is connected is unconfirmed; it is a functional test.

From the manufacturer's data sheet: DC input two MPPT inputs of 600 W, AC input 1800 W, AC output 2800 W; DC outputs together 836 W (two USB-A of 12 W, two USB-C of 20 W, two USB-C of 140 W, a car socket of 120 W, two barrel sockets of 36 W, one XT60 of 300 W).

Decided by the maintainer on 29 December 2026: the widget does the arithmetic itself, so no template helper is needed; bars for DC in, AC in, DC out and AC out; the AC input is one bar in two parts (what charges the battery, and what is passed through to the loads), because the charging part tells how much of the shore power still reaches the battery; a compressed scale, so that a few watts are visible on a scale of thousands; the battery level and the remaining time; the level of an expansion battery is shown when it is connected, and a level of 0 % must not be taken as the sign for that, so the widget goes by the integration's "connected" entities; the net power is a signed number in the head; the power bank widget is the example that proves the structure, there is no dummy widget. Also decided by the maintainer: the type is named after the device that was tried, `aferiy_p280`, with the fixed full scales of that device; a choice of models is a later idea (T-0051). The maintainer on why these widgets are kept apart: they are made to measure, they carry assumptions of their own, and they depend on repositories outside this project. `src/integrations/README.md` and D-027 say so. Decided by the planner: the rest of the Scope.

The ESPHome configuration the entities come from, named by the maintainer: the external component `github://ylianst/esp-fbot` (https://github.com/ylianst/esp-fbot, Apache-2.0, looked at on 29 December 2026). Its description names FOSSiBOT, SYDPOWER and AFERIY P210 and P310 power stations; the P280 is not in its list and works on the maintainer's device. The entity names are not fixed by the component: they are the `name:` lines of the user's ESPHome YAML, and the endings above are those of the example in the component's README. A user who renamed them there has other endings; `REQUIREMENTS.md` and `DOCS.md` must say that the widget expects the names of the example. "Remaining Hours" and "Net Charging Power" are template sensors of that example, not values of the component, so the widget does not read them: it takes "Remaining Minutes" (`_remaining_minutes`, min) and computes the net power itself.

## Scope

### The structure

1. Integration widgets live in `pi_touch_display_light/src/integrations/<name>/`, each folder with `ui_<name>.c`, `ui_<name>.h` and `REQUIREMENTS.md`. `src/integrations/README.md` gives the rules in a few lines: what an integration widget is; that it never changes a standard widget; that its type name starts with the name of the device; what `REQUIREMENTS.md` must hold (the integration and where to get it, the version or date it was written against, every entity it reads with its ending, unit and what the value really means, helpers to create if any, known quirks, what was not tried). The files are listed in `CMakeLists.txt` like the others.
2. `wdef_t` gets two optional members, both may be `NULL`:

   ```c
   /* Writes the id of the i-th entity the widget reads besides w->entity; false when there is none */
   bool (*entity)(const ptdl_widget_t * w, int i, char * id, size_t len);
   /* Demo mode: gives the widget's entities their demo states */
   void (*demo)(const ptdl_widget_t * w);
   ```

   `ui.c` offers them to the rest of the app through `ptdl.h` (names by the builder, for example `ptdl_ui_widget_entity` and `ptdl_ui_widget_demo`). `register_entities` in `ha.c` subscribes these entities too; `ptdl_ui_entity_changed` calls the widget's `update` when one of them changes, with the widget's own entity as argument as for `location`; `ptdl_ha_demo` calls `demo` for a widget that has one and adds no branch for the type. The standard widgets keep their records and their demo branches unchanged.
3. Check what `entity_add` does when `PTDL_MAX_ENTITIES` is reached. If it fails silently, add one log line that names the limit; do not raise the limit.
4. `docs/development/decisions.md`: a new decision D-027 after D-026's group or where it fits, in the form of the others: integration widgets are allowed, live apart from the standard widgets, state what they depend on in `REQUIREMENTS.md`, do the arithmetic the integration leaves to the user, and are all compiled into the one image (why: one image for all users, a widget costs a few KiB, the size limit of the check guards it; revisit: when the limit is reached).
5. `docs/development/architecture.md`: the folder, the two new members, and the steps for adding an integration widget.

### The widget

6. Type name `aferiy_p280`, `PTDL_W_AFERIY_P280` at the end of the enum, the name at the end of `types[]`. Files in `src/integrations/aferiy_p280/`.
7. The user chooses one entity: the battery level of the power bank (ending `_battery`). The widget takes the object id without that ending as the prefix and appends the endings named in Context, with the domain `binary_sensor` for the two "connected" entities. If the chosen entity does not end in `_battery`, the widget reads nothing else and shows one line that says which entity to choose (English and German).
8. Full width only; the height as small as the content allows. Content:
   - Head: the label (`name`, default "Power bank" / "Powerbank"); the battery level, large; behind it, smaller, the level of each expansion battery whose "connected" entity is `on` ("+ 64 %", or "+ —" when its level is not a number); the net power into the battery as a signed whole number of watts (total input minus "Output", "+978 W" / "−23 W", a real minus sign); and on the right "full in 25 min" / "voll in 25 min" when the time to full is above 0, otherwise "lasts 1.7 h" / "reicht noch 1,7 h" when the remaining minutes are above 0, otherwise nothing. Times: below 60 min in minutes, below 48 h in hours with one decimal, from there in whole days ("7 d" / "7 T").
   - Four rows, each with a label, a bar and the watts as a whole number: "DC in" (DC input, full scale 1200 W), "AC in" (total input minus DC input, 1800 W), "DC out" ("Output" minus "Total Output", 1000 W), "AC out" ("Total Output", 2800 W). German labels: "DC ein", "AC ein", "DC aus", "AC aus".
   - The AC in bar has two parts: first what charges the battery ("AC Input Power", at most the whole), then the rest, passed through to the loads, in a dimmer colour. Behind its number, when the charging part is above 0: "1001 W charging" / "1001 W laden" in the dim text colour.
   - Bar length: `sqrt(value / full scale)` of the track, at most 1; for the two-part bar the whole length is computed from the sum and divided between the parts in proportion to their watts.
   - Every computed value is at least 0. A value whose sources are not all numbers shows "—" and an empty bar; nothing else in the widget depends on it.
   - Colours from `ui_common.h` and the ones the energy widget uses: inputs green, outputs orange, the passed-through part grey. Use `fmt_number` for numbers, so German gets its decimal comma.
9. `demo`: battery 82 %, first expansion battery connected with 64 %, second not connected with level `unknown`, DC input 0, total input 1809, "AC Input Power" 1001, "Output" 831, "Total Output" 808, remaining minutes 0, time to full 25. The entities must be known to the app in demo mode even without Home Assistant; see how `ptdl_ha_demo` and the entity table work and stop and report if a widget cannot create its demo entities within this design.
10. Editor (`web/editor.html`): the type list shows integration widgets in a group of their own below the standard types ("For one device" / "Für ein Gerät"), built from a list in the script so that the next one is one entry. Fields: the entity (label for this type: "Battery level of the power bank" / "Akkustand der Powerbank", numbers only) and the label. Below the fields a short note, in both languages: that the widget needs the ESPHome integration of the AFERIY P280, that the other values are found by their names, and that `DOCS.md` says more.
11. `DOCS.md`: a section "Widgets for one device" after the standard widgets, with what an integration widget is and a part for this one: what it shows, what it needs, how the values are computed (the table of Context in the user's words), and the quirks. `README.md`: one line in the list of widgets if there is such a list.
12. `REQUIREMENTS.md` of the widget, as the rules of point 1 ask, from Context.
13. Checks: two new layout files in `tools/check/layouts/`, `power_en.json` and `power_de.json`, each with one tab that holds the widget twice: first with a demo entity id that ends in `_battery`, then with a demo entity id that does not, so that the hint of point 7 is in the picture too. The existing layouts stay untouched (a tab added to them would change every picture, as the builder showed). The widget's `demo` must not move the counter by which `ptdl_ha_demo` varies the states of the other widgets; `tools/mock_ha.py` gets the twelve entities and `tools/test_app.py` a run that shows the widget's entities are subscribed and that a change of one of the derived entities reaches the widget (follow how the existing runs assert; if the test cannot see the second, say so in Verification and do not build a new test aid).
14. `config.yaml`: the new type in the list of widget types of the options schema. `CHANGELOG.md` and version 0.6.0 in `config.yaml` and `ptdl.h`; the state line of `docs/PROJECT.md`.

Not in scope: switches of the power bank (inverter, outputs), the USB port powers, a setting for the full scales, half width, smoothing, moving or changing any standard widget or its demo branch.

## Acceptance criteria

- [x] The widget's files are in `src/integrations/aferiy_p280/` with a `REQUIREMENTS.md`; `src/integrations/README.md` has the rules
- [x] Neither `ha.c` nor `ui.c` names the new widget type apart from the table `defs` (`config.c` and `config.yaml` name it, as they name every type); no standard widget file is changed
- [x] The picture of `power_en.json` shows the hint for the second widget, and for the first the head with 82 %, "+ 64 %", "+978 W" and "full in 25 min", and four rows with 0, 1809 (two parts, "1001 W charging"), 23 and 808 W; the German picture the same in German
- [x] All 13 pictures that existed before are byte-identical
- [x] The mock test shows that the derived entities are subscribed
- [x] The editor offers the type in its own group with the note, and saving a layout with it works (editor script check passes; say how the page was tried)
- [x] `python3 tools/check.py` passes with no limit in `budgets.json` raised; the Verification names executable size and peak memory before and after
- [x] D-027, `architecture.md`, `DOCS.md`, `CHANGELOG.md` and the version are in the same change

## Verification

Run on 29 December 2026 in the working tree, on amd64, without the device.

- `python3 tools/check.py`: all steps pass, no limit changed. Before: executable 883 of 1010 KiB, image 19170 of 22000 KiB, peak memory 13568 of 16000 KiB. After: 895, 19183 and 13824 KiB.
- Pictures: rendered before the change and after it, compared with `diff -r`: the 13 old ones are byte-identical, `power_en-tab0.png` and `power_de-tab0.png` are new.
- Looked at the new pictures. English: "Power bank", "82 %", "+ 64 %", "+978 W", "full in 25 min"; DC in 0 W with an empty bar; AC in 1809 W with a full bar, green for a little over half and then grey, "1001 W charging"; DC out 23 W and AC out 808 W in orange. The second card, "Wrong entity", holds only the line "Choose the battery level (its entity ends in _battery)". German the same: "Powerbank", "voll in 25 min", "DC ein", "AC ein", "DC aus", "AC aus", "1001 W laden", "Bitte den Akkustand wählen (Entität endet auf _battery)". These layouts have one tab, so the tab bar and the name "Power" do not show.
- `python3 tools/test_app.py`: the new run "widget for one device" passes; one entity in the layout leads to one subscription with all twelve. The automatic test does not see that a change of a derived entity arrives: `--states` prints only the entities a widget names itself. (The report on the blocked ticket said otherwise; that was wrong.)
- That change was tried by hand instead, with a picture of the app against the mock, which sends 831 and then 845 for `_output_power` (nothing of this is in the repository): the picture shows +964 W and DC out 37 W, so the value arrived and the widget was drawn again.
- Other states tried by hand the same way: discharging ("reicht noch 47,9 h", "−2905 W", AC out above its full scale with a full bar), days ("reicht noch 7 T"), two expansion batteries with one level unknown ("+ —  + 100 %"), one connected at 0 % ("+ 0 %"), one not connected but with a level (not shown), net 0, single values and all derived entities missing (dashes and empty bars, the rest unaffected).
- The entity limit: a layout with more than 64 entities gives one log line for each one left out, with its name and the limit.
- Editor: the page was run in jsdom against the app and the mock, not in a real browser. The type is in the group "For one device" / "Für ein Gerät" below the standard types, with its own entity label, suggestions for numbers and the note, in both languages. Choosing it, entering the entity and "Save and show" stored the layout, and the app rebuilt the panel with the widget (picture looked at).

Not verified: the look of the editor in a browser, and everything under Functional test.

## Functional test

- [x] The widget on the device shows the same watts as the power bank's own display, for a DC load alone, an AC load on battery, and AC input with loads
- [x] With AC input and an AC load: the two parts of the AC in bar and "... W charging" make sense, and the net power has the right sign
- [x] With solar on the DC input: DC in shows it, and AC in with its charging part still fits (not observed before this ticket)
- [ ] "lasts ..." while discharging and "full in ..." while charging appear and change over
- [ ] Without an expansion battery nothing is shown for it (with one connected its level appears: to be tried when the maintainer has one)
- [x] The editor shows the type in its own group with the note; a chosen entity that is not the battery level gives the hint on the panel
- [x] The other tabs are as before

## Log

- 2026-12-29 planner-fable: functional test none -> pending. Needs the power bank
- 2026-12-29 wolkstein: draft -> ready. All open points answered by the maintainer
- 2026-12-29 wolkstein: ready -> in_progress. Branch ticket/T-0039
- 2026-12-29 ticket-builder-complex: Baseline before any change: check.py passes; executable 883 of 1010 KiB, image 19170 of 22000 KiB, peak memory (english-tab0.png) 13568 of 16000 KiB; 13 pictures
- 2026-12-29 ticket-builder-complex: Also noticed, no decision taken: the options schema in config.yaml lists the widget types, so aferiy_p280 must be added there for YAML layouts; the Scope names config.yaml only for the version
- 2026-12-29 ticket-builder-complex: in_progress -> blocked. BLOCKED: Wrong: Scope 13 (a tab 'Power' in both existing check layouts) contradicts the criterion that all other pictures stay byte-identical. The tab bar is part of every picture; german.json has one tab, so its hidden bar appears and the page gets shorter. Tried on the unchanged app, layout copies outside the repository, a value widget as stand-in: tab added to both layouts = all 13 old pictures change; the widget in two layout files of its own = none change, two new ones. Need: a decision between (A) two new layout files, english.json and german.json untouched (recommended; also keeps the only picture without a tab bar), or (B) the tab in the old layouts and a criterion that allows the changed pictures. No code written yet
- 2026-12-29 planner-fable: blocked -> in_progress. Decision A: the widget gets two layout files of its own; config.yaml schema added to the Scope
- 2026-12-29 ticket-builder-complex: Decision: time left is on the label's line and the net power below it, right-aligned: all head values in one line do not fit 720 px with two expansion batteries
- 2026-12-29 ticket-builder-complex: Decision: when the total is known but "AC Input Power" is not, the AC in bar is grey and the text says "— charging", so an unknown part is not taken for 0
- 2026-12-29 ticket-builder-complex: Decision: the editor does not take the label from the chosen entity for integration widgets (that would be the name of the battery sensor); the default label is shown as placeholder
- 2026-12-29 ticket-builder-complex: Decision: the limit line is written for each entity left out, with its id, as for invalid ids, so the user sees which values are missing
- 2026-12-29 ticket-builder-complex: in_progress -> review. Structure for integration widgets and the aferiy_p280 widget built; check passes, old pictures byte-identical
- 2026-12-29 planner-fable: The builder was stopped by accident after it had written the Verification and before its commit; the planner committed its work unchanged on the branch after reading it
- 2026-12-29 wolkstein: finished ticket/T-0039 at 0553574a174de4f954ff1c869f8c6302cbec195b
- 2026-12-29 planner-fable: review -> done. Reviewed by the planner, see Result
- 2026-12-30 maintainer: Maintainer, 30 December 2026, version 0.6.0 on the device: all values are kept apart correctly, also the DC input and the split of the outputs. Item 1 ticked. The DC input was seen with a correct value; whether the charging part of the AC bar still fits with solar connected was not said, so that item stays open. The report that the widget showed nothing was a missing entity in the editor, see T-0054
- 2026-12-30 maintainer: functional test, ticked item(s) 2, 3, 6, 7. ticked on GitHub

## Result

Integration widgets have their place: `src/integrations/<name>/` with a `REQUIREMENTS.md`, the rules in `src/integrations/README.md`, decision D-027, a group "For one device" in the editor and a section in `DOCS.md`. A widget's record can name further entities (`entity`) and give them demo states (`demo`); `ha.c` subscribes them and `ui.c` updates the widget when one changes, without naming a type. The first such widget, `aferiy_p280`, is in version 0.6.0.

Review by the planner: the changes to `ui.c`, `ui_common.h`, `ha.c`, `ptdl.h`, `config.c`, `config.yaml`, the whole widget file, the editor change, `REQUIREMENTS.md`, the rules, D-027, the changelog and the new section of `DOCS.md` were read. `python3 tools/check.py` was run again and passed (executable 895 of 1010 KiB, image 19183 of 22000 KiB), no limit raised. The pictures were rendered again: the 13 old ones are byte-identical to those from before the change, and the German picture of the widget was looked at and shows what the criterion asks, with the hint for the wrong entity. No name or value of a private installation is in the change (searched).

The ticket was blocked once: the planner had asked for a new tab in the existing check layouts and for unchanged pictures at once. The widget got layouts of its own.

Not verified, see Functional test: everything on the real power bank, DC input, an expansion battery, and the editor in a real browser (the builder ran the page in jsdom). The mock test shows that the twelve entities are subscribed; that a change of a derived entity redraws the widget was tried by the builder by hand only.

Noted, not changed: an entity id so long that prefix and ending do not fit 95 characters is cut off silently and its value is then not found.
