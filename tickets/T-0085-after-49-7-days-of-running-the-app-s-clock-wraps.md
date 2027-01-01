---
id: T-0085
title: After 49.7 days the app's clock wraps: no reconnect, floods of requests and log lines
type: bug
state: done
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/main.c, pi_touch_display_light/src/ha.c, pi_touch_display_light/src/ptdl.h]
commits: [356b1f6]
functional_test: confirmed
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

- [x] With the clock set shortly before the wrap, the app crosses it: one `Alive:` line per interval, one statistics request per five minutes, and a connection lost after the wrap is opened again within seconds
- [x] The way the clock was set for the test is not in the release, or is one of the small aids the architecture document allows, and is named there
- [x] Every use of `ptdl_uptime_ms()` is listed in the Verification with why it is safe
- [x] `python3 tools/check.py` passes

## Verification

The three comparisons now keep the time of the last event and compare `now - then` with a duration, as the
ping and receive timeouts do: a difference of two unsigned times is right across the wrap, and a wrong
guess can delay an action by no more than its own interval. The connection attempt keeps the time and the
pause (`try_ms`, `try_wait_ms`: 5 s, or 60 s after a refused login). The heartbeat keeps the time of the
last beat and the next interval; the interval no longer depends on `now < 600000` once it is 600 s, which
would have been true again after the wrap. Two more places of the same kind were changed: the `--run` loop
of the snapshot mode compared with an end time, and the uptime in `Alive:` lines and on the hardware test
screen wrapped like the run's length. All of these now use `ptdl_uptime_s()`, which does not wrap.

The release has no test clock. The test harness (outside the repository) links the unchanged `main.c` and
`ha.c` with a fake display and a wrapped `clock_gettime`, so the real main loop runs against `mock_ha.py`.

Before the fix (0.7.5), clock started 60 s before the wrap: 1851 `Alive:` lines, 1847 statistics requests,
no new connection in the 60 s after the mock dropped it (90 s), and `stop signal 15 after 89 s`.
The flood of `Alive:` lines at the start is partly made by the test clock, which starts late.

After the fix:

- Start 60 s before the wrap, dropped 30 s after it: `connection lost (closed by server), retrying` at
  90.0 s, `connected` at 90.2 s; 3 `Alive:` lines (the early ones); `stop signal 15 after 4295050 s`.
- Clock moved at 660 s to 400 s before the wrap (a panel that has its 600 s interval): `Alive:` lines
  600 s apart across the wrap (`uptime 71576 min` at 667.7, `uptime 71586 min` at 1267.7). The connection
  opened before the wrap and dropped 32 s after it was open again within 0.2 s. The jump itself gave one
  `connection lost (no answer)`, one extra `Alive:` line and one extra request: effects of the test clock.
- Start 100 s before the wrap, not dropped until 330 s: statistics requests at 0.5 and 300.5 s (200 s
  after the wrap), and one more at 330.2 s with the reconnect.
- `--snapshot --demo --run 5` with the wrap 2 s in ran its 5 s; `--run 0` ended at once.

Every use of `ptdl_uptime_ms()` in `src/`:

| Where | Why it is safe |
|---|---|
| `ha.c` `request_energy`, `energy_ms` | read as `now - energy_ms > 300000` |
| `ha.c` `on_message`, `last_rx_ms` | read as `now - last_rx_ms` |
| `ha.c` `on_message`, `try_ms` (login refused) | read as `now - try_ms < try_wait_ms` |
| `ha.c` `ptdl_ha_poll`, both readings of `now` | only differences, or stored as `try_ms`, `last_rx_ms`, `last_ping_ms` |
| `main.c` `tick_cb` | LVGL subtracts ticks unsigned (`lv_tick_diff`); on the device the DRM driver replaces this tick anyway |
| `main.c` main loop | `now - beat_ms >= beat_wait` |
| `main.c` `run_snapshot` | `(int32_t)(ptdl_uptime_ms() - start) < run_s * 1000` |
| `main.c` `main` | only sets the starting point |
| `ui_switch.c` `hold_begin`, `switch_hold` | `now - u->seen`, capped at 100 ms |

`python3 tools/check.py`: every step PASS (17 pictures, executable 895 of 1010 KiB, mock test, touch
66 of 66, rules, tickets). Not verified: anything on the device.

## Functional test

- [x] With 0.7.6 the panel works as before: it connects, shows live values and writes its `Alive:` lines

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0085
- 2027-01-01 ticket-builder: functional test pending -> pending
- 2027-01-01 ticket-builder: in_progress -> review. the app's times are compared as differences; version 0.7.6
- 2027-01-01 wolkstein: finished ticket/T-0085 at 21cbff564d7380b3092521c04c48937e20c84517
- 2027-01-01 planner-fable: reviewed. Read the change to `ha.c`, `main.c`, `ptdl.h` and `test.c` line by
  line: every comparison is a difference of two times against a duration; the beats come at 5 s,
  20 s, 60 s, every 60 s up to 600 s and every 600 s after, as before; the first attempt to connect
  and the one after a saved layout come at once, as before. `python3 tools/check.py` in the working
  tree: all nine steps PASS, touch 66 of 66. Accepted. The builder's runs across the wrap were not
  repeated by the planner. The builder's side finding (the idle time of LVGL wraps too) went to
  T-0091.
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 1. 0.7.6 ran five hours as before; the log has the connection and the Alive lines
- 2027-01-01 maintainer: functional test pending -> confirmed

## Result

The three comparisons the ticket names, and a fourth in the `--run` loop, compare a difference of
two times with a duration. The shown uptime comes from a 64-bit count and stays right. Shown by
the builder with the app linked against a clock that can be moved, run against the mock Home
Assistant: before the change 1851 `Alive:` lines and 1847 statistics requests in 90 s around the
wrap and no reconnect; after it one line and one request per interval and a reconnect within a
second. That test clock is not in the repository. Not tried on the device; nobody waits 50 days.
