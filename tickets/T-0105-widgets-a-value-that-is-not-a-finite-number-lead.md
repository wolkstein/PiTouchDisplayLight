---
id: T-0105
title: Widgets: a value that is not a finite number leads to undefined steps when it is drawn
type: bug
state: ready
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui_gauge.c, pi_touch_display_light/src/ui_bar.c, pi_touch_display_light/src/ui_weather.c, pi_touch_display_light/src/ui_energy.c, pi_touch_display_light/src/config.c, pi_touch_display_light/src/ha.c]
commits: []
functional_test: pending
---

## Goal

A state or attribute from Home Assistant that is not a finite number ("nan", "inf", 1e308) is
shown as what it is, a value that is not there, and no widget computes with it.

## Context

- Found by the builder of T-0102 beside the findings of the fuzzing, each confirmed with the
  sanitizer build (scripts kept outside the repository in `/home/wolke/ptdl-harness/t0102/`:
  `outside.py` shows the three, `widgets.py` renders with damaged input):
  1. A sensor whose state is the text `nan` on a gauge: undefined step at `ui_gauge.c:81` (line of
     0.7.7). The most likely of these in real use: `strtod` reads "nan" and "inf" as numbers, and a
     sensor can report them. `ui_bar.c` uses the same `fraction()` and was not run.
  2. Forecast temperatures of 1e308 and -1e308: `ui_weather.c:225`.
  3. Energy `change` values that add up to infinity: `ui_energy.c:108`.
  4. By reading only: `acc`, `base`, `last` and `price` in `trips.json` take infinity and would be shown.
- Why the fuzzing did not find them: its targets replace the widgets with stand-ins; only the
  parsers run. The renders with the sanitizer build use the demo data, which has no such values.
- One place to decide first: whether the number is refused where it enters (`ha.c`, where a state
  or attribute is read as a number; `config.c` for the trip file), so that every widget is safe at
  once, or in each widget. The first is the smaller change and covers widgets to come; say what a
  widget then shows (as for an entity that is unavailable).
- `ha.c` is at its limit of 600 lines: a change there may need the split first; say so rather
  than squeezing.

## Scope

1. The decision above, and the places it leaves.
2. Cases for the check: layouts or mock states with `nan`, `inf` and a huge number for each widget
   type that computes with a number, rendered with the sanitizer build, so that a widget to come
   is covered too.
3. Whether a fuzz target can draw what it parsed, or why not.
4. A line in `CHANGELOG.md` and a version.

## Acceptance criteria

- [ ] The three confirmed places are shown with the sanitizer build before, and give no report after
- [ ] Every widget type that computes with a number is rendered with `nan`, `inf`, `-inf` and 1e308 under the sanitizers without a report, in the check
- [ ] What each widget shows for such a value is said, and is not a made-up number
- [ ] `python3 tools/check.py`, its `sanitize` and its `fuzz` mode pass

## Verification

The runs before and after, and pictures of the widgets with such values.

## Functional test

- [ ] On the display after the update: gauges, bars, weather and energy show what they showed before

## Log

- 2027-01-01 planner-fable: written from what the builder of T-0102 found beside his ticket.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending

## Result
