---
id: T-0034
title: Log the system's free memory at start and in the heartbeat
type: feature
state: in_progress
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [docs/PROJECT.md, pi_touch_display_light/src/main.c, pi_touch_display_light/CHANGELOG.md, pi_touch_display_light/DOCS.md]
commits: []
---

## Goal

On 28 December 2026 the app was killed with SIGKILL four seconds after a start at boot (T-0015). A shortage of memory on the 1 GB device is suspected but not proven, and the app's log says nothing about the system it runs on. Make the log show how much memory the system had left, so that the next such end explains itself. This is diagnostics, not a fix.

## Context

`main.c` writes a heartbeat line `Alive: uptime N min, RSS X MB, N loops` once a minute for ten minutes and every ten minutes after that; `status_kb(key)` reads a value from `/proc/self/status`. The system's figures are in `/proc/meminfo` (`MemTotal`, `MemAvailable`, in kB), which a container can read. The log is the only window into the device, and Home Assistant's log view is narrow: keep lines short. A process killed with SIGKILL cannot write anything, so the information has to be in the log before it happens: at the start, and often enough in the first minute, when the device is busiest after a boot.

## Scope

- One line at the start, before the display is opened: `System: N MB RAM, N MB available`.
- The heartbeat line gets the available memory: `Alive: uptime N min, RSS X MB, system N MB free, N loops`.
- Two extra heartbeat lines early, at 5 and at 20 seconds of uptime, because the kill of T-0015 came four seconds after the start. They use the same format (uptime in seconds there: decide on a clear form and keep the minute lines as they are).
- If `/proc/meminfo` cannot be read, leave the figure out instead of printing a wrong one.
- Version 0.5.3: `config.yaml`, `PTDL_VERSION` in `src/ptdl.h` (not in the context list: it is one line, `#define PTDL_VERSION`), and a `CHANGELOG.md` entry that says what the new figures are for. Mention the line in `DOCS.md` where the log is described, if it is.

Not in scope: reacting to low memory in any way; reading anything else about the system.

## Acceptance criteria

- [ ] The start of the log shows total and available memory of the system
- [ ] Heartbeat lines show the available memory, including two within the first 20 seconds
- [ ] `python3 tools/check.py` passes without raising a limit
- [ ] Version 0.5.3 with a changelog entry

## Verification

`python3 tools/check.py`. The heartbeat only runs with a real display (`run_drm`), so its lines cannot be seen locally: say so, and add a Device check section with what the maintainer should see in the log after the update. The start line can be seen in a snapshot run if you print it before the modes divide; show it.

## Device check

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py device T-0034 pending_

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 planner-fable: ready -> in_progress. Branch ticket/T-0034

## Result

