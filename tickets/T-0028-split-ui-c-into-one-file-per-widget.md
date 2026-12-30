---
id: T-0028
title: Split ui.c into one module per widget, each with its own .c and .h
type: chore
state: done
tier: complex
created: 2026-12-28
updated: 2026-12-30
depends: [T-0026, T-0027, T-0031]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui.c, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/CMakeLists.txt]
commits: [c17888f]
functional_test: confirmed
---

## Goal

`ui.c` holds every widget in 1355 lines and grows with each one. A ticket for one widget should need to name one small file, and two builders should not have to edit the same file. Split it along the widgets, without changing what the panel does.

## Context

`ui.c` is divided by comment banners into fonts, helpers, weather, numbers (gauge, bar, value), switch, trip meter, places, energy and common. Every widget has `*_build` and `*_update` functions; per-widget LVGL objects live in one struct `wui_t`; shared helpers (`box`, `label`, `fmt_number`, colours, the font pointers) are `static`. `widget_build`, `widget_update`, the clock timer and `ptdl_ui_create` in the common part dispatch by widget type. Places and the trip meter keep some state in file-level statics.

## Scope

The maintainer's requirement (28 December 2026): every widget is a small module with its own
`.c` and its own `.h`, so that work on one widget means reading two small files.

- Widget modules, each `ui_<name>.c` with `ui_<name>.h`: `weather` (the large and the compact
  weather widget: they share the condition table and one update function), `gauge`, `bar`,
  `value`, `switch`, `trip`, `places`, `energy`.
- Gauge, bar and value share `number_update` and a few helpers today. Give each its own module
  and put what they share into `ui_number.c`/`ui_number.h`, which only those three include. If
  the shared part turns out to be most of the code, so that three modules would be nearly
  empty shells, stop and report with the line counts instead of deciding yourself.
- A widget's header declares only what the common part needs from it: its build and update
  functions (and destroy or timer functions where they exist). Everything else in the module
  is `static`.
- `ui_common.h` (private to the UI, included by every `ui*.c`): `wui_t`, colours and sizes,
  the font pointers, and the shared helpers (`box`, `label`, `fmt_number` and the like), which
  lose their `static` and get the prefix `ui_` only where a name would otherwise clash. Their
  code stays in `ui.c`.
- `ui.c` keeps fonts, helpers, the common part (`widget_build`, `widget_update`, the clock,
  tabs, footer, `ptdl_ui_create`, `ptdl_ui_destroy`, `ptdl_ui_press`) and includes the widget
  headers. `ptdl.h` stays the only header for the rest of the app and does not change.
- This is a pure move: no change of behaviour, of names visible outside the UI, or of the
  layout of anything on screen; `wui_t` stays one struct in this ticket (T-0032 gives each
  widget its own state). Improvements you notice become notes in the log for later tickets.
- `architecture.md` describes the modules and says how a new widget is added; `CMakeLists.txt`
  lists the files.

## Acceptance criteria

- [x] The pictures written by `tools/check.py render` are byte-identical before and after the split
- [x] `python3 tools/check.py` passes, including the size and memory limits, without raising one
- [x] No new compiler warnings
- [x] Every widget has its own `.c` and `.h`; no widget module includes another widget's header
- [x] No file of the UI is longer than about 450 lines, or the log says why one is
- [x] architecture.md describes the new files

## Verification

You were given a working tree: work and commit only there. Before changing anything, run `tools/check.py render` into a directory outside the repository; after the split, render again and compare the files. Run the full check. Run the debug build under valgrind as building.md describes for lifetime errors, with at least one panel reload through the editor API.

What was run:

- `tools/check.py render` from the untouched tree and after the split, then `diff -r`: all 13 pictures byte-identical.
- `python3 tools/check.py`: all steps pass, no limit changed, no compiler warnings.
- Compared the sorted lines of the old `ui.c` with those of all new files: apart from `static`, banners and includes only the lines named in the log differ.
- Debug builds of the old and the new sources under valgrind (musl, amd64), in containers without network: `--demo --run 40` with the places detail open and four reloads through the editor API, switching between both check layouts; and against the mock server with `--press` on a switch the mock does not know, once with a reload while the tap waits, once until the wait runs out. Old and new: 0 errors, 0 bytes lost.
- The waiting switch without valgrind: `...` after 3 s, `—` after 12 s (looked at both pictures).

Not verified: taps on the trip meter and places buttons (no picture or test runs their handlers; the code is moved unchanged), and anything on the real display.

## Functional test

- [x] After the update the panel looks as before; a switch, a footer button, the trip meter buttons and the places categories, radius and details still react to a tap.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 planner-fable: Scope changed before the start, on the maintainer's word: one module per widget with its own .c and .h instead of one file per group with one internal header
- 2026-12-28 planner-fable: ready -> in_progress. Branch ticket/T-0028
- 2026-12-28 ticket-builder-complex: Stop condition checked, not met. `number_update` was split along its `if` branches: needle and arc went to the gauge, the bar's fill to the bar. Shared `ui_number.c` has 28 lines; `ui_gauge.c` 78, `ui_bar.c` 45, `ui_value.c` 18 (the value widget itself is that small: an 8-line build function)
- 2026-12-28 ticket-builder-complex: What is not a literal move: `number_update` as above, without its two checks for objects that the widget always has; the pending timer of a switch calls `switch_update` directly instead of through `widget_update`; two lines of the clock timer became `weather_clock`, the two places calls in `widget_update` became `places_update`; `page_h` moved to `ui.c`
- 2026-12-28 ticket-builder-complex: Notes for T-0032. Members of `wui_t` with two meanings: `d` (gauge diameter; trip meter: wide layout), `track_w` (weather: track width; places: inner width). `ui.c` still knows widget details: the clock timer (trip once a minute, places every second, weather through `u->clock`), `pending` in `ptdl_ui_destroy`, card border and padding of the switch in `widget_build`, `ptdl_ui_press`. `pl_cat`, `pl_radius` and `pl_item` in `ui_places.c` are shared by all places widgets and survive a reload
- 2026-12-28 ticket-builder-complex: functional test none -> pending
- 2026-12-28 ticket-builder-complex: in_progress -> review. ui.c split into one module per widget; pictures byte-identical
- 2026-12-28 planner-fable: finished ticket/T-0028 at 8136e3178f045775a2721446b217b248cbccd7e6
- 2026-12-28 planner-fable: review -> done. Review passed
- 2026-12-30 maintainer: functional test, ticked item(s) 1. ticked on GitHub
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

Every widget is a module with its own `.c` and `.h`; the largest is places with 314 lines, `ui.c` has 321. Reviewed by the planner independently of the builder's proof: pictures rendered from main before the merge and from the staged squash after it, all 13 byte-identical; full check with seven PASS and unchanged size and memory; the number, bar, value and switch modules and `ui_common.h` read in full; no widget module includes another widget's header. The changes that are not a literal move (listed in the log) were read and accepted. The builder's notes for the next step are in T-0032.
