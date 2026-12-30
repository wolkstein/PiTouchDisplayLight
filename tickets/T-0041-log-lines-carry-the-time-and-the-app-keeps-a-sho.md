---
id: T-0041
title: Log lines carry the time, and the app keeps a short record of its starts
type: feature
state: done
tier: standard
created: 2026-12-28
updated: 2026-12-31
depends: []
context: [docs/PROJECT.md, docs/development/builder.md, docs/development/building.md, docs/development/architecture.md, pi_touch_display_light/src/main.c, pi_touch_display_light/src/config.c, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, tools/test_app.py, tools/check.py]
commits: [6b8103b]
functional_test: confirmed
---

## Goal

When the app is found stopped, its log must say when it last ran and how often it started. Today the log has no time of day and holds only the current start, so a stop found hours later cannot be matched with the Supervisor log (T-0015, 28 December 2026). This is diagnostics in the sense of "Debugging" in `docs/development/workflow.md`: it explains nothing by itself, it makes the next occurrence readable.

## Context

How it is today:

- `ptdl_log` in `main.c` writes every line to stdout; the Supervisor shows that as the app log. No line carries a time. The app log starts anew with each start of the container.
- The handlers for stop and fatal signals write with `put_str`, because they must be safe inside a signal handler. They stay as they are.
- LVGL's own messages go through `printf` and stay as they are.
- The time zone is set when Home Assistant has answered (`setenv("TZ", ...)` in `ha.c`, logged as `Home Assistant: time zone ...`). Whether the container already has `TZ` at start is not known. Lines before that may therefore be in another zone than lines after it; that is accepted, and the reason why the zone is printed where a date is printed.
- `/data` survives restarts and updates. `config.c` keeps `panel.json` and `trips.json` there, each with an environment variable that names another path for development (`PTDL_PANEL_FILE`, `PTDL_TRIP_FILE`). Write the new file the way `config.c` writes `trips.json`.
- On 28 December 2026 the app log stopped after the line at 5 s although the app ran on (T-0015). The app ignores SIGPIPE (`signal(SIGPIPE, SIG_IGN)`), so a lost standard output is silent. The record of runs must therefore be written directly to its file and must not depend on standard output.
- `tools/test_app.py` and `tools/check.py` look at the beginning of app log lines (`startswith("State: ")`, `"Home Assistant: connected"`, `"Options:"`). They have to skip the time.
- The device may have no network time after a power cycle; a wrong clock must not break anything. Durations keep using `ptdl_uptime_ms` (monotonic).
- Rule 1 of the project is simplicity and low memory: fixed buffers, no log framework, no growing file, no new dependency.

Decisions taken by the planner:

1. Every line written by `ptdl_log` starts with the local time and a space: `HH:MM:SS `. This holds in every mode, snapshot included; one code path.
2. The first line of a start also names date and zone: `Pi Touch Display Light 0.5.4 (process 7), 2026-12-28 16:42:50 CET`.
3. The record of runs is the file `/data/runs.log`, or the path in the environment variable `PTDL_RUNS_FILE`. In snapshot mode it is used only when that variable is set, so that checks do not write anywhere by accident.
4. Lines of the record, one per event, date and time with zone first:
   - `2026-12-28 16:42:50 CET start 0.5.4`
   - `2026-12-28 23:10:02 CET stop signal 15 after 667 s` (written where the app logs `Stopped by signal`; in snapshot mode with the variable set, at the normal end as `stop signal 0 after N s`)
   - `2026-12-28 16:43:10 CET log output lost` (see 6)
5. At a start, after the `System:` line: read the file into a fixed buffer, print `Earlier runs:` and its lines indented by two spaces through `ptdl_log` (nothing if there is none), then write the file again with its last 19 lines plus the new `start` line. A stop line is appended. So the file holds 20 lines after a start and a few more at most until the next one.
6. When a write in `ptdl_log` fails (`ferror(stdout)` after the flush), the app appends `log output lost` to the record, once per run, and clears the error. Nothing else changes: the app keeps running.
7. The forced exit in `on_alarm` and fatal signals do not write to the record. A start line that is not followed by a stop line is exactly the sign that the run did not end in order.
8. A missing, unreadable, unwritable or oversized file is never an error: no record, one log line at most, the app runs.

## Scope

The eight points above, in `main.c`; the two tools skip a leading `HH:MM:SS ` when they look at app log lines; `DOCS.md` gets a short part on reading the log (times, `Earlier runs:`, what a start without a stop means); `docs/development/architecture.md` names `runs.log` among the files in `/data`; changelog line and version 0.5.4 in `config.yaml` and `ptdl.h`.

Not in scope: times in lines written from signal handlers or by LVGL; any reaction to a missing stop line; restarting or keeping the app alive; changes to how the time zone is found; anything about the cause of T-0015.

## Acceptance criteria

- [x] Each `ptdl_log` line begins with `HH:MM:SS `; the version line ends with date, time and zone
- [x] A second start prints `Earlier runs:` with the start and the stop of the first
- [x] After a run ended with SIGKILL, the next start shows that run's `start` line with no `stop` line after it
- [x] After 25 starts the file holds 20 lines
- [x] With the file path pointing to a directory that does not exist, the app runs and renders as before
- [x] With standard output closed early (for example piped into `head -n 3`), the app runs on and the record gets one `log output lost` line
- [x] `DOCS.md`, `architecture.md`, `CHANGELOG.md` updated; version 0.5.4 in `config.yaml` and `ptdl.h`
- [x] `python3 tools/check.py` passes

## Verification

`python3 tools/check.py`: PASS for build (no warnings), render (13 pictures), budgets (executable 883 of 1010 KiB, image 19169 of 22000 KiB, peak memory 13568 of 16000 KiB), mock test, YAML files, editor script, tickets. The mock test reads the lines after the time was stripped, so it also covers that change in `test_app.py`.

The criteria were tried with a shell script inside `pi-touch-display-light:dev` (amd64, `--network none`, `TZ=Europe/Berlin`, `PTDL_RUNS_FILE=/out/runs.log`, `--snapshot ... --demo`):

- Times: every line written by the app began with `HH:MM:SS `; the first read `23:50:36 Pi Touch Display Light 0.5.4 (process 7), 2026-12-28 23:50:36 CET`.
- Second start printed `Earlier runs:` with `... CET start 0.5.4` and `... CET stop signal 0 after 0 s` of the first.
- `kill -9` during `--run 30`: the next start showed that run's `start` line and no stop line.
- `kill -TERM` during `--run 30`: the record got `stop signal 15 after 4 s`.
- 25 starts: 20 lines right after a start (also after 10 runs), 21 after the last run had appended its stop line.
- `PTDL_RUNS_FILE=/nonexistent/runs.log`: one line `Runs: cannot write ...`, exit 0, picture byte-identical to one without a record.
- Snapshot without the variable: nothing created in `/data`.
- `--run 8 | head -n 3`: exit 0, picture written, record holds `start`, one `log output lost`, `stop signal 0 after 8 s`.
- A 5000 byte file is left as it is (`Runs: ... is too large, no record`); a directory as path gives `cannot be read, no record`; a line cut short is kept as a line of its own.
- Without `--snapshot` and without the variable, with a volume at `/data` and no display: `/data/runs.log` got its `start` line (zone UTC, as no `TZ` was set); the app then ended with `no DRM card`, without a stop line.

Not verified: the stop line written in `run_drm` (it needs a display; it calls the same `runs_stop` as the snapshot mode), and everything on the device (times, zone before Home Assistant answers, behaviour after a power cut). As for `trips.json` the file is not synced to disk, so a power cut within a few seconds of a write may lose it.

## Functional test

- [x] The times in the app log match those of the Supervisor log
- [x] After a restart of the app the log shows `Earlier runs:` with a `start` line and a `stop signal 15` line of the run before
- [x] After the panel has run for at least a minute, pull the power: the next start shows that run's `start` line with no `stop` line after it
- [x] The panel works as before

## Log

- 2026-12-28 wolkstein: draft -> ready. Specified with the maintainer's report of 28 December 2026; tier raised to standard because it touches the tools and the docs
- 2026-12-28 wolkstein: ready -> in_progress. Branch ticket/T-0041
- 2026-12-28 ticket-builder: functional test none -> pending
- 2026-12-28 ticket-builder: in_progress -> review. Times in the app log and /data/runs.log built, version 0.5.4; check.py passes; functional test open
- 2026-12-28 wolkstein: finished ticket/T-0041 at 9aaf0aa578a08b05bdc72a42013e80cebe52411c
- 2026-12-28 planner-fable: review -> done. Reviewed by the planner, see Result; four items wait for the device
- 2026-12-29 wolkstein: Device, 0.5.4, 29 December 2026: the maintainer installed the update; the app log now carries clean times. Whether they match the Supervisor log was not said, so no item is ticked yet
- 2026-12-30 planner-fable: Planner, 30 December 2026, read over SSH from the device (version 0.6.0): the last app log line was stamped 13:54:02, a heartbeat that comes every ten minutes, and the host clock said 14:02:44 at the reading; the Supervisor's own lines carry the same local time. Item 1 ticked. The heartbeat counted 2020 minutes of uptime with no reset among the 88 lines that could be read (23:24 to 13:54), so the app has run without a restart since about 04:14 on 29 December; there was therefore no restart to show Earlier runs, and items 2 and 3 stay open. Only about the last hundred lines of the app log could be read this way
- 2026-12-30 maintainer: functional test, ticked item(s) 2. ticked on GitHub
- 2026-12-30 planner-fable: functional test, ticked item(s) 3. Seen in the app's log on 30 Dec after the maintainer cut the power: the record of runs shows 'start 0.7.1' of 17:52 followed directly by the start of 18:08, with no stop line between them.
- 2026-12-31 maintainer: functional test, ticked item(s) 4. The panel works as before, said by the maintainer on 31 Dec with 0.7.2 installed.
- 2026-12-31 maintainer: functional test pending -> confirmed

## Result

Version 0.5.4. `ptdl_log` puts the local time before every line; the version line ends with date, time and zone. `/data/runs.log` (or `PTDL_RUNS_FILE`) holds the last starts and orderly stops and is printed under `Earlier runs:` at each start; a failed write to standard output adds `log output lost` once per run. `tools/check.py` and `tools/test_app.py` skip the time.

Review by the planner: the change was read in full, `python3 tools/check.py` passed in the working tree, and the tries with SIGKILL and with a closed standard output were repeated with the same results. Accepted as built, with two things known and left: a record file of 2048 bytes or more switches the record off until the file is removed (the app itself keeps it near 1 kB), and the file is not synced, so a power cut within seconds of a write can lose a line. `docs/PROJECT.md` now names version 0.5.4; `docs/development/building.md` got the new variable, which the scope had not listed.

Not verified: the stop line in `run_drm` and everything on the device, see Functional test.
