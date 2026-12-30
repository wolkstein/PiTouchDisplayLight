---
id: T-0032
title: Each widget owns its state, and a table connects the widgets to the common part
type: chore
state: done
tier: complex
created: 2026-12-28
updated: 2026-12-30
depends: [T-0028]
context: [docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/src/ui_common.h, pi_touch_display_light/src/ui.c, pi_touch_display_light/src/ui_bar.c, pi_touch_display_light/src/ui_bar.h, pi_touch_display_light/src/ui_energy.c, pi_touch_display_light/src/ui_energy.h, pi_touch_display_light/src/ui_gauge.c, pi_touch_display_light/src/ui_gauge.h, pi_touch_display_light/src/ui_number.c, pi_touch_display_light/src/ui_number.h, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/ui_places.h, pi_touch_display_light/src/ui_switch.c, pi_touch_display_light/src/ui_switch.h, pi_touch_display_light/src/ui_trip.c, pi_touch_display_light/src/ui_trip.h, pi_touch_display_light/src/ui_value.c, pi_touch_display_light/src/ui_value.h, pi_touch_display_light/src/ui_weather.c, pi_touch_display_light/src/ui_weather.h]
commits: [632c0be]
functional_test: confirmed
---

## Goal

After T-0028 every widget has its own `.c` and `.h`, but two things still tie them together: one struct `wui_t` holds the LVGL objects of all widget types, and the common part of `ui.c` dispatches by `switch` on the widget type. Adding a widget therefore still means editing shared code in several places. Make a widget self-contained: its state is its own, and the common part learns about it from one line in a table.

## Context

State of the code on 29 December 2026 (after T-0028), which this ticket starts from:

- `ui_common.h` defines one struct `wui_t` with the LVGL objects of all widget types. `widget_build` in `ui.c` allocates one for every widget and footer button, whatever its type, and stores it in `w->ui`.
- `ui.c` knows the widget types in six places: the `switch` in `widget_update`; the `switch` in `widget_build` and, just before it, the border and padding of the switch card; `ptdl_ui_press` (only switches); `ptdl_ui_energy_changed` (finds energy widgets and calls `energy_update`); `clock_timer` (trip meter once a minute, places every second, weather clock when `u->clock` is set); `ptdl_ui_destroy` (deletes the `pending` timer of a switch).
- Fields each module uses: bar `card name value sub bar`; gauge `card name value sub arc needle pts d`; value `card name value sub`; switch `card name value pending`; trip `card name value sub d t_*`; places `card p_* track_w`; energy `card e_*`; weather (both types) `card value sub icon clock date place place_txt h_* d_* track_w`.
- Two fields have two meanings: `d` is the gauge diameter and "wide layout" in the trip meter; `track_w` is the track width in weather and the inner width in places.
- `number_text` in `ui_number.c` is shared by gauge, bar and value and reaches `u->value` and `u->sub`.
- Event and timer callbacks reach the state through `w->ui`: `ui_switch.c` (the pending timer), `ui_trip.c`, `ui_places.c`.
- Places keeps `pl_cat`, `pl_radius` and `pl_item` in file-level statics, shared by all places widgets. They survive a reload of the layout, so the chosen category and radius stay when the layout is saved in the editor.
- `ptdl_ui_places_changed` and `ptdl_ui_places_wiki_changed` are defined in `ui_places.c` already.
- No picture and no test runs the tap handlers of the trip meter and of places; `--press` reaches only switches and footer buttons. These handlers are changed here without a check that runs them, so read each one again after the change; the maintainer tries them on the device.

Why now: T-0039 (widgets for one integration, in a folder of their own) needs a widget to be addable without editing shared code in many places.

## Scope

Decisions, taken by the planner:

1. `ui_common.h`: `wui_t` shrinks to what the common part needs, and a widget type is described by one record:

   ```c
   /* First member of every widget's own state, so the common part can reach the card */
   typedef struct { lv_obj_t * card; } wui_t;

   /* What the common part knows about a widget type */
   typedef struct {
       size_t size;                                                  /* of the widget's state */
       void (*build)(ptdl_widget_t * w, int width);
       void (*update)(ptdl_widget_t * w, const ptdl_entity_t * e);
       void (*tick)(ptdl_widget_t * w, const struct tm * tm);        /* once a second, or NULL */
       void (*destroy)(ptdl_widget_t * w);                           /* before the state is freed, or NULL */
   } wdef_t;
   ```

2. Every module defines its own state struct in its `.c` file, with `wui_t` as the first member and only its own fields after it, with plain names (no `t_`, `p_`, `e_` prefixes needed any more). `d` becomes a diameter in the gauge and a `bool wide` in the trip meter; `track_w` becomes the track width in weather and an inner width in places. The functions take the state from `w->ui`. The module's header exports only its record, for example `extern const wdef_t gauge_def;`; weather exports `weather_def` and `weather_compact_def`, which differ in `build` only. Functions that are used only through the record become `static`.
3. `ui.c` gets one table, indexed by the widget type, and nothing else that names a type except `ptdl_ui_press`:

   ```c
   static const wdef_t * const defs[] = {
       [PTDL_W_WEATHER] = &weather_def, [PTDL_W_WEATHER_COMPACT] = &weather_compact_def,
       ...
   };
   ```

   - `widget_build` allocates `defs[type]->size` bytes with `calloc`, creates the card as today, calls `build`, then `update` with the widget's entity as today. A type without an entry builds nothing.
   - `widget_update` calls `update`.
   - `clock_timer` calls `tick` of every tab widget that has one, in the order of the widgets. The trip meter's `tick` updates when `tm_sec == 0`, places' `tick` is today's `places_check(..., false)`, weather's `tick` is today's `weather_clock`.
   - `ptdl_ui_destroy` calls `destroy` where there is one, after `lv_obj_clean` and before `free`, as the timer is deleted today. Only the switch has one.
   - `ptdl_ui_press` stays in `ui.c` and keeps its test for `PTDL_W_SWITCH`; it reaches the card through `wui_t`.
4. The border and padding of the switch card move from `widget_build` into the switch's `build`. The order of LVGL calls on the card may change by that; the pictures decide whether it matters.
5. `ptdl_ui_energy_changed` moves into `ui_energy.c`, as the places functions live in `ui_places.c`. The energy functions get the common signatures and ignore what they do not need.
6. `number_text` takes the two labels instead of the state: `bool number_text(ptdl_widget_t * w, lv_obj_t * value, lv_obj_t * sub, const ptdl_entity_t * e, double * v)`.
7. The statics of places stay as they are, with a comment that says why: shared by all places widgets on purpose, and they must survive a reload.
8. `ptdl.h`: the comment of `ui` in `ptdl_widget_t` says that it is the widget's own state, owned by the widget's module and freed by `ui.c`.
9. `docs/development/architecture.md`: bring the description of `ui_common.h`, the section on the widget modules, the steps for adding a widget and the sentence on `ptdl_ui_destroy` in line with the code, including the line counts the tables give. Adding a widget is then: the two files with a record, one line in the table of `ui.c`, the type in `ptdl.h` and `config.c`, the editor, and a check layout.

Not in scope: any change a user can see (so no changelog line and no version bump); the tap test aid; the editor; `config.c`; a place for integration widgets (T-0039). If a picture differs after the change, find the cause and remove it; if that is not possible within these decisions, stop and report.

## Acceptance criteria

- [x] `wui_t` holds only the card; no module includes the fields of another widget
- [x] `ui.c` names widget types only in the table and in `ptdl_ui_press`; no `switch` on the widget type is left in it
- [x] The pictures of `python3 tools/check.py render` are byte-identical before and after the change ("Compare pictures before and after a change" in `docs/development/building.md`)
- [x] `python3 tools/check.py` passes, with no limit in `tools/check/budgets.json` raised; the Verification names the peak memory before and after
- [x] `docs/development/architecture.md` describes the new structure

## Verification

Pictures: `python3 tools/check.py render` before the first change to the code and after it, then
`diff -r before after`: no output, "pictures unchanged" (13 pictures). `places-detail` and
`trip-running` were also looked at.

`python3 tools/check.py`: all seven steps PASS before and after, `budgets.json` untouched.

- before: `executable 883 of 1010 KiB, image 19170 of 22000 KiB, peak memory (english-tab1.png) 13568 of 16000 KiB`
- after: `executable 883 of 1010 KiB, image 19170 of 22000 KiB, peak memory (places-detail.png) 13824 of 16000 KiB`

The peak scatters from run to run in steps of 128 KiB. Five more runs each, before / after: controls tab
13568 to 13696 / 13440 to 13568, places details 13568 to 13696 / 13568 to 13952. So lower on one tab, up to
256 KiB higher on the other (the last run of the check showed 13952, places help); the cause of that difference was not looked for.

Callbacks and lifetimes, with a throwaway debug build outside the repository (not a check anyone can repeat
from the repository): a timer sent click, short click, long press, repeat and release events to every
clickable object while the layout was saved through the editor API every six seconds. One run used
`--demo`, one the mock Home Assistant, both without a network.

- Under valgrind, 200 s and 30 saves each: 0 errors, 0 bytes definitely lost. In the mock run a switch was
  destroyed 15 times while its `pending` timer was running.
- A coverage build of the same runs (80 s) shows that every tap handler and timer callback of switch, trip
  meter and places ran, the once-a-minute update of the trip meter included. This shows that they reach their
  state without a memory error, not that what they draw is right.

Only read, not run: `ptdl_ui_places_wiki_changed` (needs an answer from Wikipedia). All callbacks that reach
the state through `w->ui` were read again after the change: `switch_pending_over`, `switch_clicked`,
`trip_go`, `trip_reset`, `trip_reset_hint`, `trip_price`, `places_chip`, `places_radius`, `places_close`,
`places_row_clicked`.

Not verified: real touch, the real display and a real Home Assistant; see the functional test.

## Functional test

- [x] Every tab looks as before, and the values still follow Home Assistant
- [x] A switch on a tab and a footer button still switch, and show the waiting state until Home Assistant confirms
- [x] Trip meter: start, stop and reset work, the price buttons work, and the running time moves on each minute
- [x] Places: choosing a category and a radius works, a place opens its details, and the details close again
- [x] The clock of the weather widget runs
- [x] Saving a layout in the editor rebuilds the panel without a crash, and places keeps its category and radius

## Log

- 2026-12-29 planner-fable: functional test none -> pending. Tap handlers and timers are not run by any check
- 2026-12-29 wolkstein: draft -> ready. Written from the code after T-0028; decisions by the planner
- 2026-12-29 wolkstein: ready -> in_progress. Branch ticket/T-0032
- 2026-12-29 ticket-builder-complex: Decisions inside the scope: the member of type wui_t is called base in every state; the internal functions of places take only the widget and read the state from w->ui; def_of() in ui.c checks the type against the table, so a type without an entry builds nothing
- 2026-12-29 ticket-builder-complex: The name label of gauge, bar, value and trip stays a field as listed in Context, although it is only written, never read
- 2026-12-29 ticket-builder-complex: in_progress -> review. State per widget, table of records in ui.c; pictures byte-identical, check.py passes
- 2026-12-29 wolkstein: finished ticket/T-0032 at 7036008075047d6bd59cd2e09cde4c8430210969
- 2026-12-29 planner-fable: review -> done. Reviewed by the planner, see Result
- 2026-12-30 maintainer: functional test, ticked item(s) 1, 2, 3, 4, 5, 6. ticked on GitHub
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

`wui_t` holds only the card. Each widget module defines its own state and exports one record (`wdef_t`); `ui.c` finds it in the table `defs` and names a widget type nowhere else, apart from `ptdl_ui_press`. Adding a widget is now two files and one line in that table, besides the type in `ptdl.h` and `config.c`, the editor and a check layout.

Review by the planner: the changes to `ui.c`, `ui_common.h`, the headers, switch, energy, number, places and the trip meter were read line by line and follow the decisions; of weather, gauge, bar and value the structure was read, and their drawing is covered by the identical pictures. `python3 tools/check.py` was run again in the working tree and passed, `budgets.json` untouched. The peak memory of that run was 13952 KiB, a value the check also showed on `main` before this change; it scatters by a few steps of 128 KiB, so no change can be read from it.

Not verified: real touch and a real Home Assistant, see Functional test. The builder's run of all tap handlers under valgrind was made with a throwaway build and cannot be repeated from the repository; T-0050 would make it a check.

Follow-ups: T-0038 quoted the old signature of `places_check` and was corrected; T-0048 (D-012 names the old place for releasing timers; `config.c` counts the widget types with a fixed 9); T-0049 (log entries of an agent are filed under the git user).
