---
id: T-0057
title: Switches and buttons can ask for a hold before they act
type: feature
state: in_progress
tier: complex
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, docs/development/decisions.md, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/src/ui_common.h, pi_touch_display_light/src/ui_switch.c, pi_touch_display_light/src/ui.c, pi_touch_display_light/src/config.c, pi_touch_display_light/src/main.c, pi_touch_display_light/config.yaml, pi_touch_display_light/web/editor.html, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, tools/test_app.py, tools/check/cases.json, tools/check/layouts/english.json]
commits: []
device_check: pending
---

## Goal

A switch widget or footer button can be given a hold time: the finger has to stay on it for that many seconds before it acts. Asked for by the maintainer on 30 December 2026, because the panel switches real loads in a vehicle and a touch in passing must not do that. While the finger is down, a bar grows from left to right across the whole button and shows the progress.

## Context

- `ui_switch.c` is the switch widget and every footer button. Today `LV_EVENT_CLICKED` calls `switch_clicked`: it returns when the display is off or Home Assistant is not online, else it sends the service call (`ptdl_ha_activate`), shows "..." and starts the `pending` timer (T-0010). The button changes colour only when Home Assistant reports the new state (`switch_update`); that is decision D-007, the panel never assumes a state, and it stays.
- An entity that is triggered and has no state (`ptdl_is_push_entity`: button, scene, script) uses the same code.
- `ptdl_ui_press` in `ui.c`, used by `--press` in snapshot mode and by `tools/test_app.py`, sends `LV_EVENT_CLICKED` to the card of a switch.
- While the display is off the first touch only wakes it; every handler returns early when `ptdl_screen_off` is set (see "Things that are easy to get wrong" in `architecture.md`).
- A widget that owns a timer deletes it in the `destroy` of its record; saving a layout in the editor can rebuild the panel while a finger is down.
- Options of a widget are parsed in `parse_widget` of `config.c` (for widgets and footer entries alike), declared in the schema of `config.yaml`, offered by `FIELDS` and the footer's field list in `web/editor.html`, and described in `DOCS.md`.
- Test aids so far are environment variables read in snapshot mode (`PTDL_DEMO_DETAIL`, `PTDL_TEST_CATEGORY`) and cases in `tools/check/cases.json`.

Decided with the maintainer on 30 December 2026: the hold time is set per widget; 0 means a tap as today and is the default, so existing layouts do not change; the bar is drawn in a weakened colour, because the real state only comes with the answer of Home Assistant; the bar always shows the state the hold leads to, in weakened form: turning on, the widget's colour; turning off, the dark colour of a button that is off, running over the solid colour; the action is sent the moment the bar is full, with the finger still down; letting go earlier, or sliding off the button, cancels and nothing is sent.

## Scope

1. Option `hold`: seconds, a number from 0 to 5, default 0, for `switch` widgets and footer entries. In `ptdl_widget_t`, in `parse_widget` (a value outside the range is treated as the nearest limit), in the schema of `config.yaml` for widgets and footer, in the editor as a field for both ("Hold time in seconds (0 = tap)" / "Haltezeit in Sekunden (0 = antippen)", step 0.1), in `DOCS.md`.
2. With `hold` 0 nothing changes, not a pixel: the existing pictures of the check stay byte-identical.
3. With `hold` above 0:
   - A press starts the bar only when a tap would act today (display on, Home Assistant online). It is a child of the card behind the labels, as high as the card, clipped to the card's rounded corners, growing from the left edge to the full width in `hold` seconds, evenly.
   - Its colour: when the entity is on, `COL_CARD` at about 60 % opacity; otherwise (off, or an entity that is triggered) the widget's colour at about 40 % opacity. Fine-tune the two values so that the bar is clearly visible and clearly weaker than the solid state, and say what you chose.
   - When the bar is full the action is sent once, exactly as a tap does today ("..." and the `pending` timer included). The full bar stays until `switch_update` runs (the new state arrived, or the pending timer gave up), which removes it. Keeping the finger down does not send again.
   - Releasing before the bar is full, the finger leaving the button, a drag that scrolls the page, the display going off and a rebuild of the panel all cancel: the bar disappears and nothing is sent. Find in the source of the pinned LVGL version which events a press, a release, a slide off the object and the start of a scroll deliver, and build on that; say in Verification what you found. If sliding off does not cancel by default, make it so for buttons with a hold time.
   - A short tap on such a button does nothing but show the beginning of the bar.
   - Nothing runs while no finger is down: the animation or timer exists only during a hold and is released in `destroy` as well.
4. `ptdl_ui_press` keeps working for a button with a hold time: it acts as a completed hold.
5. A test aid for the picture: in snapshot mode, `PTDL_TEST_HOLD=N` (0 to 100) draws the bar of every button that has a hold time at N percent, as a finger held that long would show it. A new layout `tools/check/layouts/hold_en.json` (one tab; switch widgets with a hold time, in the demo states on, off and unavailable as far as the demo gives them, and footer buttons with a hold time) and a case in `cases.json` that renders it with `PTDL_TEST_HOLD=50`. The existing layouts stay untouched. Describe the variable in `docs/development/building.md` with the others.
6. `tools/test_app.py`: the run against the mock also presses a switch that has a hold time and shows that the service call arrives.
7. `CHANGELOG.md`, version 0.7.0 in `config.yaml` and `ptdl.h`, the state section of `docs/PROJECT.md` (the heading, and "hold time for switches" where the confirmed and unconfirmed things are listed), `architecture.md` where it describes the switch module or what is easy to get wrong.

Not in scope: a hold for the trip meter or places; a confirmation dialog; a different hold time for on and off; sound; any change to a button without a hold time.

## Acceptance criteria

- [ ] `hold` is accepted for switch widgets and footer entries in the options, the stored layout and the editor, and documented
- [ ] All pictures that existed before are byte-identical
- [ ] The picture of the new case shows the bar at half width in the weakened colour for a button that is off, the dark bar over the solid colour for one that is on, and the labels readable on both
- [ ] The mock test presses a button with a hold time and the service call arrives
- [ ] The Verification says, from the LVGL source, how release, slide off and scroll cancel, and how each was tried or why it could not be
- [ ] `python3 tools/check.py` passes with no limit raised; the Verification names executable size before and after

## Verification

_To be filled in after the work. No check moves a finger: say plainly which of the cancel paths were run (for example by sending the events in a throwaway build outside the repository, under valgrind for the rebuild while held) and which were only read._

## Device check

- [ ] A button with a hold time of 1.5 s: a short tap does nothing; holding shows the bar growing evenly and switches when it is full, about 1.5 s
- [ ] The bar is clearly visible and weaker than the real state, turning on and turning off; the real colour comes when Home Assistant answers
- [ ] Letting go early cancels; sliding the finger off the button cancels; scrolling the tab with the finger starting on the button cancels
- [ ] A footer button with a hold time behaves the same; a button without one acts on a tap as before
- [ ] With the display off, the first touch only wakes it, also when it is held
- [ ] Saving a layout in the editor while a button is held does no harm

## Log

- 2026-12-30 planner-fable: device check none -> pending. A hold needs a finger on the real display
- 2026-12-30 wolkstein: draft -> ready. Decided with the maintainer; written out by the planner
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0057

## Result

