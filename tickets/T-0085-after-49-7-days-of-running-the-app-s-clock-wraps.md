---
id: T-0085
title: After 49.7 days the app's clock wraps: no reconnect, floods of requests and log lines
type: bug
state: in_progress
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/main.c, pi_touch_display_light/src/ha.c, pi_touch_display_light/src/ptdl.h]
commits: []
functional_test: pending
---

## Goal

The app counts its running time in milliseconds in 32 bits, which start again at 0 after 49.7
days. Three places compare such times as absolute numbers and go wrong around that moment. The
panel is meant to run for weeks; it has never run 50 days, so this has not been seen.

## Context

Found by a read of the code (T-0082) and traced, not reproduced:

- `ptdl_uptime_ms()` in `main.c` returns `uint32_t` and wraps at 2^32 ms.
- `ha.c`, `ptdl_ha_poll`: `if(now < next_try_ms) return;`. `next_try_ms` is written only when a
  connection attempt ends. If the connection holds across the wrap and is lost afterwards, `now`
  is small and `next_try_ms` large: no attempt to connect until the clock has reached the old
  value again, up to 49 days. Only a saved layout (`ptdl_ha_reset`) or a restart ends it.
- `ha.c`: `now > energy_next_ms`, with `energy_next_ms = ptdl_uptime_ms() + 300000` in
  `request_energy`. In the last five minutes before the wrap the sum wraps to a small number and
  the condition holds on every pass of the main loop: thousands of statistics requests to Home
  Assistant, each answer parsed.
- `main.c`, main loop: `now >= next_beat` and `next_beat += 600000`. The last beat before the wrap
  makes `next_beat` small; for up to 167 s every pass writes an `Alive:` line and reads two files
  in `/proc`; after the wrap the line can be missing for weeks.
- Sound already, as the model: `now - last_ping_ms > 30000` and `now - last_rx_ms > ...` in the same
  function compare differences, which are right across the wrap. `architecture.md`, "Things that
  are easy to get wrong", says: read the clock after the poll.
- `runs_stop` and the line `Stopped by signal` report the wrapped time as the run's length.

## Scope

1. Make the three comparisons right across the wrap, in the way the sound ones are (a time of the
   last event and a difference), or by another way that is as simple; say which and why.
2. The length of the run in `Stopped by signal` and in the record of runs is right after 50 days.
3. Look through `src/` for every other use of `ptdl_uptime_ms()` and say for each that it is safe.
4. A line in `architecture.md`, "Things that are easy to get wrong".
5. Version 0.7.6 in the four places and a section 0.7.6 in `CHANGELOG.md` with a line for this.

## Acceptance criteria

- [ ] With the clock set shortly before the wrap, the app crosses it: one `Alive:` line per interval, one statistics request per five minutes, and a connection lost after the wrap is opened again within seconds
- [ ] The way the clock was set for the test is not in the release, or is one of the small aids the architecture document allows, and is named there
- [ ] Every use of `ptdl_uptime_ms()` is listed in the Verification with why it is safe
- [ ] `python3 tools/check.py` passes

## Verification

Run the app against the mock Home Assistant with the clock starting a minute before the wrap; say
what the log shows across it, and what happens when the mock closes the connection afterwards.

## Functional test

- [ ] With 0.7.6 the panel works as before: it connects, shows live values and writes its `Alive:` lines

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0085

## Result
