---
id: T-0102
title: Unexpected values from Home Assistant or a map server: a crash and undefined steps
type: bug
state: in_progress
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0097, T-0099]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ha.c, pi_touch_display_light/src/config.c, pi_touch_display_light/src/places.c, tickets/T-0097-fuzzing-on-github-the-parsers-that-read-input-fr.md]
commits: []
functional_test: pending
---

## Goal

The fuzzing of T-0097 found one input from Home Assistant that ends the app with a crash, and
seven places where an unexpected number leads to a step the C standard leaves undefined. All
eight are closed, and the three fuzz targets that were left out because of them run on GitHub.

## Context

- The findings F1 to F8, each with the input that shows it, the sanitizer's line and whether it
  can be reached in the running app, are in the Verification of T-0097 (a context file of this
  ticket). Line numbers there are those of 0.7.7 before T-0099; find the places by function.
  - F1, `ptdl_entity_get` called from `apply_entities` in `ha.c`: an event whose `"a"` or `"c"` is an
    array gives a NULL key to `strcmp`. Shown as a real crash (SIGSEGV) of the normal app image
    against a mock. Home Assistant does not send this, but the app must not fall over what its
    peer sends. The point was in T-0091 as a doubt.
  - F2, `apply_energy_stats`: a `start` outside the range of `time_t`. Beside it, seen by reading:
    `local_midnight` ignores a NULL from `localtime_r`.
  - F3 to F5, `parse_time`: overflow in year, month and offset.
  - F6, F7, `ptdl_trip_load` in `config.c`: a double outside the range of `long` or `time_t`; only by
    a damaged or edited `/data/trips.json`.
  - F8, `ptdl_geo_dir` in `places.c`: a position that is not finite gives a NaN distance that passes
    the radius check; from a map server, also an own `places_server`.
- The builder of T-0097 kept a copy of the app with all eight patched in the scratchpad to look
  behind them; it is not part of the repository and not the fix. Decide each place on its own:
  what is a sensible range, and what happens to a value outside it (the entry is skipped; nothing
  is clamped into a plausible-looking wrong value).
- `tools/check/fuzz/left_out.json` names the three targets left out, and the comment at the top of
  `.github/workflows/fuzz.yaml` names them too.
- Goes out with 0.7.7 (decided by the maintainer on 2027-01-01; 0.7.7 is not pushed before this
  ticket is in).
- Seen by the builder of T-0099: the status of the places list reads "1 places" for one place
  (`places_status` in `ui_places.c`); since T-0099 small radii answer at once and show it more often.
- F8 is still there after T-0099 (replayed by the builder of T-0097: `places.c:110` then). The same
  kind of comparison is in `places_render` of `ui_places.c` (`if(km > pl_radius[pl_cat]) continue;`),
  which a NaN passes too. The fuzz target `places` is already adapted to T-0099.
- T-0099 changed two signatures the fuzz target `places` may use: `parse_places` (`float * full_km`
  instead of `bool * truncated`) and `ptdl_places_request` (one more `bool wait`).

## Scope

1. The eight places, and `local_midnight`. With them the small wording fault: "1 place" / "1 Ort".
2. The inputs of T-0097 as seeds under `tools/check/fuzz/corpus/`, the three targets off
   `left_out.json`, the workflow comment changed.
3. A line in `CHANGELOG.md`: what a user could have noticed is the crash; say it plainly.
4. `architecture.md` where line counts change. `places.c` is over its limit of 600 lines (T-0101
   splits it): add as little as needed there and do not split here.

## Acceptance criteria

- [ ] Each of the inputs F1 to F8 is replayed (`python3 tools/fuzz.py --replay`) before and after: a report before, none after
- [ ] The crash of F1 is shown with the normal app image against a mock before, and gone after
- [ ] `python3 tools/check.py fuzz` runs all five targets for 60 s without a finding; ten minutes each for `ha`, `config` and `places` once, with the numbers of inputs
- [ ] What happens to a value outside its range is said for each place, and no widget shows a made-up value for it
- [ ] `python3 tools/check.py` and `python3 tools/check.py sanitize` pass

## Verification

The replays, the mock run for F1, and the fuzz runs with their times.

## Functional test

- [ ] On the display after the update: the widgets with data from Home Assistant (values, forecast, energy, trip meter) show what they showed before
- [ ] After the push: the run "Fuzzing" on GitHub ends green with all five targets

## Log

- 2027-01-01 planner-fable: written from the findings of T-0097.
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0102

## Result
