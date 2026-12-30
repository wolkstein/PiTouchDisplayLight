---
id: T-0057
title: Switches and buttons can ask for a hold before they act
type: feature
state: done
tier: complex
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, docs/development/decisions.md, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/src/ui_common.h, pi_touch_display_light/src/ui_switch.c, pi_touch_display_light/src/ui.c, pi_touch_display_light/src/config.c, pi_touch_display_light/src/main.c, pi_touch_display_light/config.yaml, pi_touch_display_light/web/editor.html, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, tools/test_app.py, tools/check/cases.json, tools/check/layouts/english.json]
commits: [622f6ca]
functional_test: confirmed
review: independent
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

- [x] `hold` is accepted for switch widgets and footer entries in the options, the stored layout and the editor, and documented
- [x] All pictures that existed before are byte-identical
- [x] The picture of the new case shows the bar at half width in the weakened colour for a button that is off, the dark bar over the solid colour for one that is on, and the labels readable on both
- [x] The mock test presses a button with a hold time and the service call arrives
- [x] The Verification says, from the LVGL source, how release, slide off and scroll cancel, and how each was tried or why it could not be
- [x] `python3 tools/check.py` passes with no limit raised; the Verification names executable size before and after

## Verification

**Checks.** `python3 tools/check.py` passes, no limit raised. Budget line before: executable 895 of 1010 KiB, image 19186 of 22000 KiB, peak memory 13824 of 16000 KiB (places-detail). After: executable 895, image 19186, peak memory 13568 (english-tab0; it varies from run to run). The stripped file has the same 916304 bytes before and after because sections are padded; `size` shows the growth, text 888534 to 889840 bytes (+1.3 KB).

**Pictures.** `check.py render` before any change (15 pictures) and after (17): `diff -r` names only the two new files, all 15 old ones are byte-identical. There are two new ones, not one, because every layout is also drawn plain: `hold_en-tab0.png` and the case `hold-half.png`.

Looked at `hold-half.png`: the left half of every button with a hold time is covered, with a sharp edge in the middle and the card's round corners on the left; the 3 px border runs in front of it. On: the solid blue, orange, yellow or green is darkened on the left, the dark label readable on both halves. Off and push button (Horn): the left half is a weak blue, yellow or red on the dark card, the light name readable on both halves. Unavailable: the bar in weak blue, border and labels grey as always. The button without a hold time has no bar. Weakest spot: the small grey "Off" on the bar of a yellow button (calculated contrast 2.5:1; name 6.3:1). Opacity chosen: 30 % turning on, 40 % turning off; 40 and 60 were tried first, and dark labels on the 60 % bar were hard to read.

**Mock test.** `python3 tools/test_app.py`: all eight pass, the new one is "service call after a hold": one `homeassistant.toggle` arrives and the app has the new state. It goes through `ptdl_ui_press`, so no time is held there.

**What LVGL 9.6.1 does** (read in `lv_indev.c`, `lv_indev_scroll.c`, `lv_obj.c`, `lv_obj_tree.c`, `lv_evdev.c`):

- Press: `PRESSED` once, then `PRESSING` with every reading (33 ms) as long as the button is the active object. A finger dragged onto a button gives `PRESSING` without `PRESSED`, so it starts nothing.
- Release: `RELEASED`, then `CLICKED` unless a scroll is under way, however long the press was. A button with a hold time therefore ignores the click of a finger.
- Slide off: by default (`PRESS_LOCK` is set for every object) no event at all, and lifting the finger outside is still a click. Without the flag the button gets `PRESS_LOST`. The flag is removed for buttons with a hold time only.
- Scroll: `SCROLL_BEGIN` goes to the page, not to the button, which only loses its pressed state and still gets `PRESSING`. It shows in `lv_indev_get_scroll_obj`, which is asked before any time is counted.
- After `lv_indev_wait_release` (waking touch): no `PRESSING` any more, `PRESS_LOST` when the finger is lifted.
- Rebuild: handlers of a deleted object are removed before the touch is reset, so none runs on freed state. The new button under the finger gets no `PRESSED`.

**Finger, run.** A throwaway build outside the repository: the app's sources plus a pointer device fed by a script, through the real LVGL touch handling, against the mock server, hold time 1 s. All 35 runs sent what was expected, with pictures looked at for the main ones:

- Full hold on a tab and in the footer, on, off and push button: sent once, 1.04 to 1.07 s after the touch, also with the finger down for 3 s more. Without an answer the full bar and "..." stay after the release and go after 10 s. A second hold sends again.
- Nothing sent: early release, short tap, three taps in a row, slide off a footer button upwards or to its neighbour (`PRESS_LOST`), slide off and back, dragged onto the button, vertical scroll (also 40 ms before the bar was full), swipe to the next tab, display off during the hold, waking touch held for 3 s, panel reload and rebuild while held, connection lost, state changed elsewhere, main loop blocked for 2 s with the finger lifted meanwhile or still down.
- Still sent: a small movement on the button, a change of attributes only. `hold` 99 acts after 5 s; -1 and 0 act on a tap. A footer button without a hold time still acts when the finger slides off it, as before.
- The number of LVGL timers is the same before, during and after a hold.
- Under valgrind: reload and rebuild while a button is held (tab and footer), reload while the full bar waits for an answer, early release and slide off: no error, no definite leak.

**Editor, run.** The script of `editor.html` in Node with a minimal stand-in for the page: the field is there for a switch and a footer button in both languages, its value is saved, emptied it is left out. A layout with `hold` posted to the app's editor API was stored, returned, and drew the bars (`PTDL_TEST_HOLD=70`). Not looked at in a browser.

**Not run, only read or assumed:** a real touch through evdev, and a real display switched off (the build set the flag and called `lv_indev_wait_release` as `screen_power` does). A touch device that disappears during a hold: LVGL deletes it, nothing more is counted or sent, but the part of the bar drawn stays until the entity's next update. The Supervisor's check of `float(0,5)?`. All of the Functional test below.

## Functional test

- [x] A button with a hold time of 1.5 s: a short tap does nothing; holding shows the bar growing evenly and switches when it is full, about 1.5 s
- [x] The bar is clearly visible and weaker than the real state, turning on and turning off; the real colour comes when Home Assistant answers
- [x] Letting go early cancels; sliding the finger off the button cancels; scrolling the tab with the finger starting on the button cancels
- [x] A footer button with a hold time behaves the same; a button without one acts on a tap as before
- [x] With the display off, the first touch only wakes it, also when it is held
- [x] Saving a layout in the editor while a button is held does no harm
- [x] Set a hold time of 1.5 in the editor, save, reload the page: the value is still there, and a tap on the button does nothing

## Review

Second review, independent, by the `ticket-reviewer` agent on 30 December 2026, after the ticket was done: the planner had written and reviewed it alone, and it concerns safety. The reviewer read commit 622f6ca and the LVGL 9.6.1 source, ran `tools/check.py` and the mock test in a copy, reran the builder's 35 scripted touches and 3 valgrind runs, and added 8 touches of its own.

Verdict: accept. A call went out only after the finger had rested on the button for the hold time, no completed hold sent twice, no use of freed objects found (release and click, slide off and back, scroll, display off, waking touch, rebuild while held and while waiting, second finger: nothing found). Findings, and what the planner decided:

1. Medium, reproduced: for an entity whose states are not `on` and `off` (cover, climate, media player), a change of the state during a hold does not cancel it, because only a change to or from `on` is compared; the hold then does the opposite of what its bar showed, and `DOCS.md` promises otherwise. Decided: T-0064.
2. Medium, by reading: the editor drops a hold time it cannot parse (for example `1,5` where the browser expects a point) and says "Saved"; `config.c` turns a `hold` that is not a number into 0 without a log line. The button then acts on a tap. Decided: T-0064, and one more item in the functional test here.
3. Low to medium, reproduced: a second hold before Home Assistant has answered sends a second toggle while the bar shows "turning on" again. A tap does the same today. Decided: T-0064 for buttons with a hold time.
4. Low, reproduced: a lift and a new touch between two readings of the touch (33 ms, or a stalled main loop) count as one hold. Decided: accepted; the 100 ms that count per reading at most limit it.
5. Low, reproduced: an entity that becomes `unavailable` during a hold does not cancel it. Decided: T-0064 with finding 1 (any change of the state cancels); what a button does with an unavailable entity stays with T-0061.
6. Two statements of the Verification are inaccurate: after the touch device disappears the partial bar stays until the state changes to or from `on` or the panel is rebuilt, not until the next update; and up to 100 ms more can be counted. Nothing is sent. Decided: recorded here, the Verification stays as the builder wrote it.
7. Theoretical, by reading: `lv_evdev.c` does not handle `SYN_DROPPED`; if the kernel queue overflowed during a long stall and the release were lost, LVGL would see a finger that never lifts and a hold would complete. Not tested. Decided: recorded in T-0064 as a question, not as work.

Not checked by anyone: a real finger, the real touch device, the Supervisor accepting `float(0,5)?`, the editor in a real browser.

## Log

- 2026-12-30 planner-fable: functional test none -> pending. A hold needs a finger on the real display
- 2026-12-30 wolkstein: draft -> ready. Decided with the maintainer; written out by the planner
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0057
- 2026-12-30 ticket-builder-complex: Decision: the hold is counted from LV_EVENT_PRESSING (sent with every reading of the touch, 33 ms) instead of an animation or timer. Those could fire after a pause of the main loop before the lifted finger is read, and would have to be released in destroy; this way nothing runs or can act without a finger
- 2026-12-30 ticket-builder-complex: Decision: at most 100 ms are counted per reading. After a pause of the main loop nobody knows whether the finger stayed, so the hold takes longer instead of completing by itself
- 2026-12-30 ticket-builder-complex: Decision: when the state changes to or from on during a hold, the hold is cancelled, because it would now do the opposite of what the bar shows. Changes of attributes only do not cancel
- 2026-12-30 ticket-builder-complex: Decision: a button with a hold time does not get the dimmed look while pressed; the bar is the feedback and runs over the solid colour, as the ticket says. Its border is drawn in front of the bar
- 2026-12-30 ticket-builder-complex: Decision: bar opacity 30 % (turning on) and 40 % (turning off) instead of 40 and 60: with those the labels were hard to read on the bar
- 2026-12-30 ticket-builder-complex: Decision: ptdl_ui_press still sends CLICKED; a button with a hold time acts on it only when it names no input device, which a finger's click always does
- 2026-12-30 ticket-builder-complex: in_progress -> review. hold time for switch widgets and footer buttons, 0.7.0; cancel paths run with a scripted finger outside the repository
- 2026-12-30 wolkstein: finished ticket/T-0057 at 0cedea37605feef9d8bce4919d0d81353d045bc0
- 2026-12-30 planner-fable: review -> done. Reviewed by the planner: diff read, check run, pictures compared
- 2026-12-30 planner-fable: Independent review added after done; one item added to the functional test (hold time survives saving in the editor). Findings 1, 2, 3 and 5 go to T-0064
- 2026-12-30 maintainer: functional test, ticked item(s) 1, 2, 3, 4, 5, 6, 7. ticked on GitHub
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

Built by ticket-builder-complex, reviewed by the planner on 30 December 2026: the diff read in full; `python3 tools/check.py` run again in the working tree, all steps pass (executable 895 of 1010 KiB, image 19186 of 22000 KiB); the 15 pictures of `main` rendered again and compared, all byte-identical, two new ones (`hold_en-tab0.png`, `hold-half.png`); the new picture looked at: half bars, weakened colour on buttons that are off, darkened on those that are on, labels readable, no bar on the button without a hold time. The cancel paths were run by the builder with scripted touches in a throwaway build (35 runs, 3 under valgrind); the planner did not repeat them. Accepted decisions of the builder: time is counted from the touch readings, not by a timer, with at most 100 ms per reading; a change of the state during a hold cancels it; no dimmed pressed look on a button with a hold time; opacity 30 % turning on and 40 % turning off. Not verified by anyone: a real finger on the real display, the Supervisor accepting `float(0,5)?`, the editor in a real browser; see the Functional test. Two things found on the way became drafts of their own.
