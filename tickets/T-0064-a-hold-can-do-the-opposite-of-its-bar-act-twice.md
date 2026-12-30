---
id: T-0064
title: A hold can do the opposite of its bar, act twice, or lose its time in the editor
type: bug
state: done
tier: complex
review: independent
created: 2026-12-30
updated: 2026-12-30
depends: [T-0050]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, docs/development/decisions.md, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/src/ui_common.h, pi_touch_display_light/src/ui_switch.c, pi_touch_display_light/src/config.c, pi_touch_display_light/src/ha.c, pi_touch_display_light/web/editor.html, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, tools/test_touch.py, tools/test_app.py, tickets/T-0057-switches-and-buttons-can-ask-for-a-hold-before-t.md]
commits: [5540707]
functional_test: confirmed
---

## Goal

Three faults of the hold time for switches and buttons (T-0057, version 0.7.0), found by its independent review on 30 December 2026, are fixed. In none of them a call goes out without a completed hold; in each the button does something other than it showed, or the safety function is lost unnoticed.

## Context

- The hold time is in `ui_switch.c`: `switch_hold` counts the time from `LV_EVENT_PRESSING`, `hold_done` sends the call through `switch_act` (which shows "..." and starts the `pending` timer), `switch_update` clears the bar. The section `## Review` of T-0057 holds the findings; read it.
- Finding 1, reproduced by the reviewer with a scripted finger: `switch_update` cancels a running hold with `on != u->on`, and `on` is true only for the state `on`. For a cover (`closed`, `open`), a climate entity (`off`, `heat`) or a media player, a change during the hold is not seen: an awning that is `closed`, a hold to open it, an automation opens it after 0.5 s, and the completed hold sends a toggle that closes it. The editor offers these domains for buttons. `DOCS.md` says that a change of the state in the meantime cancels. An entity that becomes `unavailable` during the hold does not cancel either (finding 5).
- Finding 2, by reading, not yet shown: in the editor the field for `hold` is a number field; when it holds text the browser cannot parse (`1,5` where a point is expected), its `value` is empty and the helper `text()` deletes the key, and the save says "Saved". In `config.c`, `get_num(j, "hold", &d)` leaves `hold_ms` at 0 for a value that is not a number, without a log line. Either way the button then acts on a tap.
- Finding 3, reproduced: while the button waits for the answer (`pending` runs, "..." and the full bar), a second completed hold sends a second `homeassistant.toggle`; a slow relay goes on and off again. A tap does the same today; that is not part of this ticket.
- The state of an entity that is triggered (`ptdl_is_push_entity`) is a time stamp that changes with every trigger.
- T-0050 brings `tools/test_touch.py`, the scripted finger with cases; this ticket depends on it and adds its cases there.
- Not shown, only read: `lv_evdev.c` of LVGL 9.6.1 does not handle `SYN_DROPPED` (finding 7). Do not work on it; if you see while reading that it can or cannot happen on this path, say so in the report.

## Scope

1. A hold is cancelled by any change of the entity's state: remember the state string when the hold starts and cancel when `switch_update` sees another one (attributes alone do not count; for an entity that is triggered, do not compare). The bar of an entity that is neither `on` nor `off` keeps the look it has today.
2. While `pending` runs, a press on a button with a hold time starts no hold: no bar restarts, nothing is sent. The full bar and "..." stay as they are until the answer or the end of the wait.
3. Finding 2: first show it (the editor's script with a stand-in for a number field whose input is bad, as the browser reports it with `validity.badInput`; and a layout with `"hold": "1.5"` for `config.c`). Then:
   - the editor accepts a comma as well as a point for `hold`, marks a value it cannot read or that lies outside 0 to 5 with the existing attention mark and a short line, and a save does not drop it silently: such a field is reported in the status line like a missing entity, and the layout is saved without `hold` only if the user was told so;
   - `config.c` logs one line when `hold` is there and is not a number, and names the entity.
4. Cases in `tools/test_touch.py` for 1 and 2 (a cover whose state changes during the hold: nothing sent; an entity that becomes unavailable during the hold: nothing sent; a second hold while waiting: one call), and in the mock test or the editor check what fits for 3.
5. `DOCS.md` where it describes the hold time, `CHANGELOG.md`, version 0.7.1 in its four places.
6. Added after the independent review of this ticket (30 December 2026):
   - The wait belongs to the entity, not to the button: while any button of the same entity waits for the answer (`pending` runs), a press on a button with a hold time for that entity starts no hold. Reproduced by the reviewer: the same pump on a tab and in the footer, both with a hold time; a hold on each while the relay is slow sent two toggles. A touch case for it.
   - A hold time outside 0 to 5 is no longer saved without `hold`: the editor saves the nearest limit (a stored 9 becomes 5, a negative one 0), marks the field and says so in the status line. Only a value that is no number at all is saved without `hold`, with the report that is there. Reason: a button that acted after 5 s must not become a tap by a save.
   - `config.c` logs as well when `hold` is a number below 0 or above 5 (it keeps using the nearest limit), so that the sentence in `DOCS.md` that a hold time is never dropped without a word is true; check that sentence against what the code does.
   - `tools/check/editor.js` also checks that the short line below a marked field is visible; the reviewer showed that the check passes with the line hidden.

Not in scope: what a tap on a button without a hold time does (T-0060, T-0061); `turn_on` and `turn_off` instead of `toggle`; finding 4 of the review (accepted).

## Acceptance criteria

- [x] The three new touch cases fail on the code before the change and pass after it
- [x] The fault of finding 2 was shown before it was changed, in the editor's script and in `config.c`; afterwards a comma works, a bad value is marked and reported at saving, and `config.c` logs
- [x] All pictures are byte-identical
- [x] `python3 tools/check.py` passes with no limit raised

- [x] Added after the review: two buttons of one entity send one call; a value outside 0 to 5 is saved as the nearest limit and reported; `config.c` logs a number outside the range; the editor check fails when the line below a marked field is hidden

## Verification

**The faults, shown on the code of 0.7.0.** The cases, the cover in the mock and `tools/check/editor.js` were written first and run before any change to the app:

- `python3 tools/check.py touch "hold: a cover" "while waiting" "after the wait" "during a hold"`: 12 of 16 pass. The failing ones are the three of the ticket and a fourth:
  - "a cover opens during a hold": one `homeassistant.toggle cover.mock_awning`, expected none
  - "the entity becomes unavailable during a hold": one toggle, expected none
  - "again while waiting does nothing": two toggles, expected one
  - "again while waiting, after only an attribute changed": two toggles, expected one. A change of attributes ended the wait, so the second hold was possible again.
- Editor: with a stand-in for the page whose number field reports text it cannot parse as an empty value with `validity.badInput`, and again in jsdom with its own number field: `1,5` and `abc` typed over a hold time of 3 were saved as a layout without `hold`, nothing marked, status "Saved. The panel shows the new layout." `9` and `-1` were saved as they are, also without a word.
- `config.c`: a layout with `"hold": "1.5"` for a widget and `"hold": "abc"` for a footer button started without any line about it.

**After the change.**

- All 62 touch cases pass (54 before; 8 new, among them the four above). The four above and "again while waiting, and the answer comes meanwhile" also pass under valgrind, as do the five marked for it.
- Editor, stand-in (now part of the step "editor script", English and German; jsdom with `1.5`, `1,5`, `abc`, 9 and an empty field agrees): `1,5` and `1.5` are both saved as 1.5; `abc`, `1,5 s`, `5,1`, `-1`, and a 9 already in the layout are marked with the line below the field, and saving says "Saved, but without the hold time, which is not a number from 0 to 5 (acts on a tap): 1 widget, 1 button." in the warning colour. Run on the old editor the same script fails.
- `config.c`: "Options: the hold time of switch.mock_pump is not a number, the button acts on a tap". The mock test checks this for a text and for `null`, and that a button without `hold` gives no line.
- Pictures: the 17 of `check.py render` before any change and after are byte-identical (sha256). Looked at pictures of the scripted finger as well: the bar on the cover at a little under half, gone with the text "open" after the change; the full bar and "..." are the same picture before a second hold, during it, and after a change of an attribute.
- `python3 tools/check.py` passes, no limit raised. Budgets before: executable 895 of 1010 KiB, image 19186 of 22000 KiB, peak memory 13824 of 16000 KiB. After: executable 895, image 19187, peak memory 13824.

**Point 6, added after the review.** Cases and checks written first and run on the code of 542f99a, then fixed. Where the paragraphs above say that a value outside 0 to 5 is saved without `hold`, this replaces them.

- Two buttons of one entity (`touch "two buttons"`): before, a hold on the tab's button while the footer's waited sent two toggles, and so did a hold while a tap on a third button without a hold time waited; now one each. Two guards passed before and after: a hold on the other button after the answer acts, and a tap on a button without a hold time while a hold waits still acts, as before. All four also pass under valgrind, with the four "while waiting" cases and the five marked ones.
- Editor (stand-in in both languages; jsdom agrees for 9 and -1): `5,1`, `99` and a stored 9 are saved as 5, `-1` and `-0,5` as 0. The field is marked, with "Outside 0 to 5: saved as 5." below it, and the status says "Saved, but with a hold time outside 0 to 5 set to the nearest limit: 1 widget, 1 button." `abc`, `1,5 s` and `-` are saved without `hold`, as before. The check failed on the editor of 542f99a for the values outside the range.
- `tools/check/editor.js` now compares the line below the field, the one of a missing entity included. With `line.hidden` always true in a copy of the editor it fails; with the editor as it is it passes.
- `config.c`: "Options: the hold time of switch.mock_lamp is 9, outside 0 to 5, using 5", and the same for -1 with 0. The mock test failed on this before and passes now. The sentence in `DOCS.md` was rewritten to what the code does.
- The 17 pictures are byte-identical to those before the ticket. `python3 tools/check.py` passes with the ticket in review (66 touch cases), no limit raised: executable 895 of 1010 KiB, image 19188 of 22000 KiB, peak memory 13824 of 16000 KiB.

**Not verified:** the editor in a real browser (the look of the mark, what a tablet's number keyboard offers), a real cover, climate entity or media player, a real finger.

**`SYN_DROPPED`, only read** (`lv_evdev.c` of LVGL 9.6.1; what the kernel does is from memory, not looked up): `_evdev_read` ignores it, so nothing asks for the real state afterwards. It can happen on this path when the main loop does not read for so long that the kernel's queue for the device fills up. A lost release then needs more events after it (another touch), or the overflow exactly at the end of the release. LVGL would see a finger that stays down until the next touch ends. A hold could complete only if the button had been pressed before and is still under the last position. Not reproduced.

## Functional test

- [x] In the editor, in the browser the maintainer uses: `1,5` and `1.5` as hold time are both kept after saving and reloading the page; `abc` is marked and reported at saving
- [x] A button for a cover with a hold time: when the cover's state changes during the hold, the bar disappears and nothing is sent
- [x] Holding a button again while it shows `...` does nothing

## Review

Independent review by the `ticket-reviewer` agent on 30 December 2026, in two rounds: commit 542f99a, and the addition 542f99a..2aaea2b that the planner asked for after the first round. Both times the reviewer read the diff, ran `python3 tools/check.py` (62 and then 66 touch cases) and the valgrind cases, ran the new cases against the code before the fix (they fail there), compared the pictures (17, byte-identical) and added ten touch cases of its own each time.

Verdict, both rounds: accept with follow-ups. The three faults are closed; no way was found for a button with a hold time to act without a completed hold, to act twice on one hold, or to refuse for good; nothing changed for buttons without a hold time.

Findings of the first round, and what the planner decided:

1. The wait belonged to the button, not to the entity (reproduced: the same pump on a tab and in the footer, two toggles). Decided: into this ticket, point 6. Built, and confirmed in the second round.
2. `DOCS.md` promised more than `config.c` did for a number outside the range. Decided: into this ticket, point 6. Built.
3. A triggered entity that becomes `unavailable` during a hold does not cancel it. Decided: T-0061.
4. A button can refuse for up to 10 s where 0.7.0 would have acted (a cover that never reports `opening` cannot be stopped through this button during the wait). Decided: accepted as the price of scope 2; the maintainer was told.
5. A text such as `"hold": "1.5"` in a stored layout is shown unmarked by the editor while the panel acts on a tap. Decided: T-0068.
6. The warning after a save is short-lived. Decided: T-0056, which is about the same weakness.
7. The editor check did not look at the line below a marked field. Decided: into this ticket, point 6. Built.

Also decided by the planner in the first round, from the builder's own doubt: a hold time outside 0 to 5 is saved as the nearest limit, not dropped (point 6).

Findings of the second round:

1. Low, reproduced: a rebuild of the panel (a layout save) forgets the wait, so a new full hold within the same 10 s sends a second toggle. It was so in 0.7.0. Decided: accepted for this ticket, T-0068.
2. Low, reproduced: the wait of a button without a hold time still ends with a change of attributes only, so a hold on a second button of the same entity can follow. Decided: T-0068, since it changes what a tap button does.
3. Low, by reading: a refused hold shows nothing on the button that is held when the wait belongs to another button. Decided: T-0068 (show `...` on every button of the entity).
4. Low, wording: a negative hold time is reported as "saved as 0" without saying that the button now acts on a tap. Decided: T-0068.
5. Very small: a value from 0 to below 0.0005 becomes a tap without a word. Decided: T-0068.

The planner read the whole change to the C code and ran `python3 tools/check.py` on `main` after the merge: all steps pass, touch 66 of 66, executable 895 of 1010 KiB, image 19188 of 22000 KiB. Not checked by anyone: the editor in a real browser, a real finger, a real cover or slow relay; see the functional test. The statement about `SYN_DROPPED` in this ticket is from reading only.

## Log

- 2026-12-30 planner-fable: functional test none -> pending. Browser and real cover needed
- 2026-12-30 wolkstein: draft -> ready. From the independent review of T-0057; T-0050 is in
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0064
- 2026-12-30 ticket-builder-complex: Decision: while a button with a hold time waits, a change of attributes only no longer ends the wait. Scope 2 says the bar and '...' stay until the answer, and a case showed that the second toggle was still possible this way. A button without a hold time keeps its behaviour
- 2026-12-30 ticket-builder-complex: Decision: the hold field of the editor is a text field with the decimal keyboard, not a number field: a browser does not tell the script what it cannot parse there, so neither a comma could be read nor the typed text kept. The up and down arrows are lost
- 2026-12-30 ticket-builder-complex: Decision: a hold time outside 0 to 5 is treated like an unreadable one, as the ticket says: marked, saved without, reported with its consequence. A 9 stored earlier acted after 5 s until then
- 2026-12-30 ticket-builder-complex: Decision: the editor check became tools/check/editor.js, a stand-in for the page run by the step 'editor script', because a lost hold time is a safety matter and node was already used there; no new dependency
- 2026-12-30 ticket-builder-complex: in_progress -> review. any change of state cancels a hold, no second hold while waiting, no hold time lost unnoticed; 0.7.1
- 2026-12-30 planner-fable: review -> in_progress. Independent review: accept with follow-ups. The planner takes four of them into this ticket before it is accepted: point 6 of the Scope
- 2026-12-30 ticket-builder-complex: Decision: whether an entity is awaited is looked up over the switch widgets and footer buttons at the press, not stored: the wait of each button stays the only record. A waiting button without a hold time counts too, but takes a tap as before
- 2026-12-30 ticket-builder-complex: Decision (point 6, replaces the one on values outside 0 to 5): the editor saves the nearest limit, marks and reports it. attention() takes a function that gives the line, because one field now has two reasons
- 2026-12-30 ticket-builder-complex: in_progress -> review. point 6: the wait belongs to the entity, hold times outside 0 to 5 become the nearest limit and are reported and logged
- 2026-12-30 wolkstein: finished ticket/T-0064 at 2aaea2bed8ca59112186d48ae81553d0eb024620
- 2026-12-30 planner-fable: review -> done. Independent review in two rounds, accept; the planner decided each finding, see Review
- 2026-12-30 maintainer: functional test, ticked item(s) 3. Tried on the device with 0.7.1, with two footer buttons for the same switch: while one shows '...' a hold of the other does nothing. Also seen: a second finger on another button sets the running bar back to nothing, and two fingers on two buttons start nothing; only one finger on one button acts.
- 2026-12-30 maintainer: functional test, ticked item(s) 1. Tried with 0.7.1 in the maintainer's browser on a tablet: 1,5 and 1.5 are both kept and shown as 1.5 after reloading the page; abc is marked orange and reported at saving.
- 2026-12-30 maintainer: functional test, ticked item(s) 2. Tried on the device with a light instead of a cover, hold time 5 s: the light was switched off at the device itself while the finger lay on the button; the bar ended, the button took the new state, and nothing was sent until the finger was lifted and put down again. This shows the cancelling on a real device. What 0.7.1 adds for entities with other states than on and off (a cover that opens, a climate mode) was not tried on a device; only the scripted touches cover it.
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

Built by ticket-builder-complex in two rounds and reviewed independently in two rounds; the section Review holds the findings and the planner's decision on each. Version 0.7.1: a change of the entity's state during a hold cancels it for every kind of entity; while a button of an entity waits for the answer, no hold begins for that entity; the editor takes a comma, saves a hold time outside 0 to 5 as the nearest limit, and marks and reports what it cannot read; the app logs such a value. Twelve new cases of the scripted finger, 66 in all. What is left is in T-0068, T-0056 and T-0061. To be tried by the maintainer: the three items of the functional test.
