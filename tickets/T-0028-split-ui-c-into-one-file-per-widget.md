---
id: T-0028
title: Split ui.c into one file per widget
type: chore
state: ready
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

- `ui.c` keeps fonts, helpers, the common part and the public `ptdl_ui_*` functions that are not specific to one widget.
- One file per widget group: `ui_weather.c`, `ui_number.c`, `ui_switch.c`, `ui_trip.c`, `ui_places.c`, `ui_energy.c`.
- A private header `ui_internal.h` with `wui_t`, the colours and sizes, the font pointers, the shared helpers and the build/update prototypes. It is included only by the `ui*.c` files.
- This is a pure move: no change of behaviour, of names visible outside the UI, or of the layout of anything on screen; no redesign of `wui_t`. Improvements you notice become notes in the log for later tickets.
- `architecture.md` describes the new files; `CMakeLists.txt` lists them.

## Acceptance criteria

- [ ] The pictures written by `tools/check.py render` are byte-identical before and after the split
- [ ] `python3 tools/check.py` passes, including the size and memory limits, without raising one
- [ ] No new compiler warnings
- [ ] No file of the UI is longer than about 450 lines, or the log says why one is
- [ ] architecture.md describes the new files

## Verification

Before changing anything, run `tools/check.py render` into a directory outside the repository; after the split, render again and compare the files. Run the full check. Run the debug build under valgrind as building.md describes for lifetime errors, with at least one panel reload through the editor API.

## Log

- 2026-12-28 planner-fable: draft -> ready

## Result

