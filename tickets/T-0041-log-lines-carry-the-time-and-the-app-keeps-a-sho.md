---
id: T-0041
title: Log lines carry the time, and the app keeps a short record of its starts
type: feature
state: draft
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [pi_touch_display_light/src/main.c, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, docs/development/builder.md]
commits: []
---

## Goal

When the app is found stopped, its log must say when it last ran and how often it started. Today the log has no time of day and holds only the current start, so a stop found hours later cannot be matched with the Supervisor log (T-0015, 28 December 2026).

## Context

- `ptdl_log` in `main.c` writes every line to stdout; the Supervisor shows that as the app log. No line carries a time. The time zone is set later, when Home Assistant has answered (`Home Assistant: time zone ...`), so early lines are in UTC unless the container already has a zone.
- The handlers for stop signals and for fatal signals write with `put_str`, not with `ptdl_log`, because they must be safe inside a signal handler. They cannot format a time with `localtime`.
- The app log starts anew with each start of the container. `/data` survives restarts and updates; the layout of the editor is stored there (`/data/panel.json`).
- The device may have no network time after a power cycle; a wrong clock must not break anything.
- On 28 December 2026 the app log stopped after the line at 5 s although the app ran on (see T-0015); the app ignores SIGPIPE, so a lost standard output is silent. The record in `/data` must be written directly to the file and must not depend on standard output.
- Rule 1 of the project is simplicity and low memory: no log framework, no growing file.

## Scope

1. Every line written by `ptdl_log` starts with the local time as `HH:MM:SS`. The first line of a start also names the date.
2. A file in `/data` records each start and each orderly stop, one line each with date, time and, for a stop, the signal and the uptime. Once a minute at most, and only if it changed, the app also notes in that file that a write to standard output failed. It keeps the last 20 lines at most. At a start the app prints the lines of earlier runs after the version line, so that a start following one without a stop line is visible in the app log.
3. `DOCS.md` says what the times and the record mean.

Not in scope: times in the lines written from signal handlers; sending the log anywhere; any reaction to a missing stop line.

## Acceptance criteria

- [ ] Each `ptdl_log` line begins with `HH:MM:SS`; the version line shows the date
- [ ] After two starts, the second prints the start and stop of the first; after a start that was killed with SIGKILL, the next start shows a start line without a stop line
- [ ] The record never holds more than 20 lines, and a missing, unreadable or unwritable file changes nothing else
- [ ] `CHANGELOG.md` line and version bump in `config.yaml` and `ptdl.h`
- [ ] `python3 tools/check.py` passes

## Verification

_To be filled in after the work. Locally: run the app in snapshot or development mode twice with a writable data directory, once ended with SIGTERM and once with SIGKILL, and show the printed record._

## Device check

_To be written by the builder: the times in the app log match the Supervisor log, and the record shows earlier starts after a restart._

## Log

## Result
