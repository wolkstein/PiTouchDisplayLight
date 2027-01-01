---
id: T-0102
title: Unexpected values from Home Assistant or a map server: a crash and undefined steps
type: bug
state: done
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0097, T-0099]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ha.c, pi_touch_display_light/src/config.c, pi_touch_display_light/src/places.c, tickets/T-0097-fuzzing-on-github-the-parsers-that-read-input-fr.md]
commits: [94ad628]
functional_test: confirmed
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

- [x] Each of the inputs F1 to F8 is replayed (`python3 tools/fuzz.py --replay`) before and after: a report before, none after
- [x] The crash of F1 is shown with the normal app image against a mock before, and gone after
- [x] `python3 tools/check.py fuzz` runs all five targets for 60 s without a finding; ten minutes each for `ha`, `config` and `places` once, with the numbers of inputs
- [x] What happens to a value outside its range is said for each place, and no widget shows a made-up value for it
- [x] `python3 tools/check.py` and `python3 tools/check.py sanitize` pass

## Verification

### What happens to a value outside its range

| | Range taken | Outside it |
|---|---|---|
| F1 | `"a"` and `"c"` of an entity update are objects, or absent | The whole message is ignored; one log line per process |
| F2 | `start` above 0 and below the year 10000 (`PTDL_TIME_END`) | The statistics row is not counted (as a row without a time was before) |
| `local_midnight` | `localtime_r` gave a date | 0, which no row matches. With F2's range no input reaches this; by reading only |
| F3 to F5 | Year 1970 to 9999, month 1 to 12, day 1 to 31, hour 0 to 23, minute 0 to 59, second 0 to 60, offset 0 to 23 h and 0 to 59 min; `sscanf` reads at most 9 digits a field | `parse_time` gives 0. A forecast entry is skipped (also one without a datetime, which was shown with a 1970 time before); a statistics row is not counted |
| F6, F7 | `since`, `from`, `elapsed` from 0 to below `PTDL_TIME_END` | As if missing, with a log line. No "since" line; a running meter without `from` counts no time for that run (`ui_trip.c`, before it would have counted from 1970); with neither `from` nor `elapsed` the state is shown without a duration |
| F8 | `lat` -90 to 90, `lon` -180 to 180 | The place is not listed |
| F8, panel position | the same, in `places_pos` | "No position: ... has no coordinates"; nothing is asked for. `places_render` also drops a distance that is NaN |

An offset written without a colon (`+0100`) was read as 100 hours and now makes the time invalid; Home Assistant writes
`+01:00`. A trip record with only one of `elapsed` and `from` damaged shows the duration of the intact part.

### What was run

Scripts and outputs are in the builder's scratch folder, outside the repository. No request left the machine.

- Before the fix, each input (now a seed) with `python3 tools/fuzz.py --replay`: F1 (`"a"` and `"c"`), F2, F3, F4, F5,
  F6, F7 (`since`, `from`) and F8 gave their report. The `local_midnight` input (`start` 9e18) gave none.
- After the fix all eleven inputs: `PASS  nothing was found`.
- F1 with the normal app image against the mock: before, `FATAL: signal SIGSEGV`, exit 139, for `"a"` and for `"c"`;
  after, exit 0, one log line for two bad messages, and the good message after them applied (`sensor.mock_level = 73`).
- F8 in the app with sanitizers, against a local stand-in for the map server: before, `places.c:110` through
  `places_render` for a place at `lat` 1e999 and for a panel position `49.41,inf`; after, exit 0, the place is not
  listed, and with that position the panel says "No position". Pictures looked at.
- "1 places" before, "1 place" and "1 Ort" after, in pictures. The forms with "complete up to" and "there are more" take
  the same word and were not drawn.
- Against the mock with a bad forecast entry, bad statistics rows and a damaged `trips.json`, under the sanitizers: the
  entry and the rows are missing, the trip meter shows "Running" without a time; picture looked at.
- `python3 tools/check.py fuzz`, exit 0, 60 s each: `config` 388202, `ha` 586171, `places` 496456, `web` 828070, `ws`
  1047267 inputs. Then `ha`, `config`, `places` for 600 s each, exit 0: 3261139, 1898485 and 2730398 inputs, nothing
  found. Both ran before the last change, which is in `ui_trip.c`, a file no target compiles.
- `python3 tools/check.py render` of the tree before and after: 17 pictures, byte-identical.
- `python3 tools/check.py sanitize`, exit 0 (17 pictures, touch 71 of 71). Its first run failed in one touch case,
  which waited for "1 places"; the case now wants "1 place" and that "1 places" is gone.
- `python3 tools/check.py`, with the ticket in `review`: exit 0, `WARN rules` for `places.c` (660 lines, 659 before).

Not verified: the device, a real Home Assistant, the workflow on GitHub.

## Functional test

- [x] On the display after the update: the widgets with data from Home Assistant (values, forecast, energy, trip meter) show what they showed before
- [x] After the push: the run "Fuzzing" on GitHub ends green with all five targets

## Log

- 2027-01-01 planner-fable: written from the findings of T-0097.
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0102
- 2027-01-01 ticket-builder: functional test pending -> pending
- 2027-01-01 ticket-builder: in_progress -> review. F1 to F8, local_midnight and '1 place' fixed; seeds added, no fuzz target left out
- 2027-01-01 wolkstein: finished ticket/T-0102 at 74cc71fc1c7cce80f9855822c3a0a7da45046d1a
- 2027-01-01 planner-fable: reviewed. Read the whole code change. Beyond the ticket and right to have:
  `ui_trip.c` (a running meter without a known start no longer counts from 1970), the range check
  of the panel's own position in `places_pos`, and the touch case that waited for "1 places". Two
  changes of behaviour, accepted: a forecast entry without a time is left out instead of shown at
  1970, and an offset without a colon makes a time invalid. In the working tree: `python3
  tools/check.py` exit 0 (touch 71 of 71, `WARN rules` for `places.c`, 660 lines) and `python3
  tools/check.py fuzz` exit 0 with all five targets (config 387,782, ha 609,714, places 506,762,
  web 874,989, ws 703,424 inputs in 60 s each). Not repeated by the planner: the replays, the mock
  run of F1, the ten-minute runs, the sanitize mode. `ha.c` is at its limit of 600 lines. What the
  builder found beside the ticket is T-0105. Accepted.
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 2. Log of the run on GitHub: config, ha, places, web and ws PASS, 5 targets in 123 s
- 2027-01-01 maintainer: functional test, ticked item(s) 1. 0.7.7 on the display: values, weather, energy and trip meter as before
- 2027-01-01 maintainer: functional test pending -> confirmed

## Result

All eight findings of the fuzzing are closed, each replayed before and after: an entity update
whose `a` or `c` is not an object is ignored and said once in the log (it ended the app with
SIGSEGV before); times from Home Assistant and from the trip file are taken only inside a range
up to the year 10000, fields of a date only inside theirs; a place or a panel position that is no
position is not used. The three targets left out run again, and ten minutes each found nothing.
"1 place" / "1 Ort". Not seen: a real Home Assistant, the real display, the run on GitHub.
