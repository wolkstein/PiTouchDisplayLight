---
id: T-0034
title: Log the system's free memory at start and in the heartbeat
type: feature
state: done
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [docs/PROJECT.md, pi_touch_display_light/src/main.c, pi_touch_display_light/CHANGELOG.md, pi_touch_display_light/DOCS.md]
commits: [c4e1d4d]
functional_test: confirmed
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

- [x] The start of the log shows total and available memory of the system
- [x] Heartbeat lines show the available memory, including two within the first 20 seconds
- [x] `python3 tools/check.py` passes without raising a limit
- [x] Version 0.5.3 with a changelog entry

## Verification

- Start line, seen in a snapshot run (`--snapshot ... --demo --tab 0`, output in a scratch directory outside the repository):
  ```
  Pi Touch Display Light 0.5.3 (process 1)
  System: 15917 MB RAM, 14776 MB available
  Layout: from the app options
  ```
  The line is printed before the modes divide, so it also appears in the DRM mode.
- Heartbeat: not run. It only runs in `run_drm`, which needs a real display, so the lines (the early ones at 5 s and 20 s, and the minute lines with `system N MB free`) are not seen locally. Checked only by reading the code.
- `python3 tools/check.py`: see the result below.

## Functional test

- [x] After the update, the log starts with `System: N MB RAM, N MB available` below the version line.
- [x] The log has `Alive: uptime 5 s, RSS X MB, system N MB free, N loops` and the same line at `uptime 20 s`, then the minute lines with `system N MB free` as before.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 planner-fable: ready -> in_progress. Branch ticket/T-0034
- 2026-12-28 ticket-builder-small: functional test none -> pending
- 2026-12-28 ticket-builder-small: in_progress -> review. Start line and heartbeat memory figures, two early heartbeats; version 0.5.3. Heartbeat not seen locally (needs DRM).
- 2026-12-28 planner-fable: finished ticket/T-0034 at ff4bc62d5d2ddf607c3d217eb110a98f5c063d83
- 2026-12-28 planner-fable: review -> done. Review passed; heartbeat lines wait for the device
- 2026-12-28 planner-fable: Device, 0.5.3, 28 December 2026: the log starts with 'System: 974 MB RAM, 368 MB available' and has 'Alive: uptime 5 s, RSS 11.2 MB, system 352 MB free, 148 loops'. First item ticked; the lines at 20 s and at the minutes were not in the excerpt yet
- 2026-12-28 planner-fable: Device, 0.5.3: lines at 5 s, 20 s and every minute seen, each with 'system N MB free' (352 to 394 MB in quiet operation). The third functional test item (unreadable /proc/meminfo) was removed: it cannot be tried on the device and was only ever checked by reading the code, as the Verification says
- 2026-12-28 maintainer: functional test pending -> confirmed. Log excerpt of 28 December 2026

## Result

Version 0.5.3 logs the system's memory. Reviewed by the planner from the branch diff: the sequence of beats was followed by hand (5 s, 20 s, then 1 to 10 min every minute, then every ten minutes, as before). The start line was seen in a snapshot run and the full check passed. The heartbeat lines themselves run only with the display: the criterion for them is ticked on the strength of reading the code, and the Functional test holds the try on the device.
