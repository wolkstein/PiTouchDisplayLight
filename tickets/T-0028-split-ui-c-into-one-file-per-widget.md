---
id: T-0028
title: Split ui.c into one module per widget, each with its own .c and .h
type: chore
state: in_progress
tier: complex
created: 2026-12-28
updated: 2026-12-28
depends: [T-0026, T-0027, T-0031]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui.c, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/CMakeLists.txt]
commits: []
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

- [ ] The pictures written by `tools/check.py render` are byte-identical before and after the split
- [ ] `python3 tools/check.py` passes, including the size and memory limits, without raising one
- [ ] No new compiler warnings
- [ ] Every widget has its own `.c` and `.h`; no widget module includes another widget's header
- [ ] No file of the UI is longer than about 450 lines, or the log says why one is
- [ ] architecture.md describes the new files

## Verification

You were given a working tree: work and commit only there. Before changing anything, run `tools/check.py render` into a directory outside the repository; after the split, render again and compare the files. Run the full check. Run the debug build under valgrind as building.md describes for lifetime errors, with at least one panel reload through the editor API.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 planner-fable: Scope changed before the start, on the maintainer's word: one module per widget with its own .c and .h instead of one file per group with one internal header
- 2026-12-28 planner-fable: ready -> in_progress. Branch ticket/T-0028

## Result

