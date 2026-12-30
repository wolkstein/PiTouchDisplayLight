---
id: T-0064
title: A hold can do the opposite of its bar, act twice, or lose its time in the editor
type: bug
state: in_progress
tier: complex
review: independent
created: 2026-12-30
updated: 2026-12-30
depends: [T-0050]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, docs/development/decisions.md, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/src/ui_common.h, pi_touch_display_light/src/ui_switch.c, pi_touch_display_light/src/config.c, pi_touch_display_light/src/ha.c, pi_touch_display_light/web/editor.html, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, tools/test_touch.py, tools/test_app.py, tickets/T-0057-switches-and-buttons-can-ask-for-a-hold-before-t.md]
commits: []
functional_test: pending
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

Not in scope: what a tap on a button without a hold time does (T-0060, T-0061); `turn_on` and `turn_off` instead of `toggle`; finding 4 of the review (accepted).

## Acceptance criteria

- [ ] The three new touch cases fail on the code before the change and pass after it
- [ ] The fault of finding 2 was shown before it was changed, in the editor's script and in `config.c`; afterwards a comma works, a bad value is marked and reported at saving, and `config.c` logs
- [ ] All pictures are byte-identical
- [ ] `python3 tools/check.py` passes with no limit raised

## Verification

_To be filled in after the work._

## Functional test

- [ ] In the editor, in the browser the maintainer uses: `1,5` and `1.5` as hold time are both kept after saving and reloading the page; `abc` is marked and reported at saving
- [ ] A button for a cover with a hold time: when the cover's state changes during the hold, the bar disappears and nothing is sent
- [ ] Holding a button again while it shows `...` does nothing

## Log

- 2026-12-30 planner-fable: functional test none -> pending. Browser and real cover needed
- 2026-12-30 wolkstein: draft -> ready. From the independent review of T-0057; T-0050 is in
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0064

## Result

