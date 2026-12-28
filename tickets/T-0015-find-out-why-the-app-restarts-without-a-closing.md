---
id: T-0015
title: Find out why the app restarts without a closing log line
type: investigation
state: blocked
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: [T-0011, T-0007]
context: [pi_touch_display_light/src/main.c, pi_touch_display_light/src/ha.c, docs/development/architecture.md]
commits: []
---

## Goal

The app has restarted several times without `Stopped by signal` or `FATAL` in its log: once in version 0.1.0, three times after a Home Assistant restart (`Stopped by signal 15 after 7 s`), and twice on 27 December 2026 during normal use. Find the cause.

## Context

What is known: saving in the editor does not restart the process (it rebuilds the panel in place), so the restarts of 27 December were not caused by that. Repeated rebuilding was stress-tested and run under valgrind without findings. Since 0.2.3 connecting no longer blocks the main loop, since 0.3.2 a blocked main loop leaves the line `forced exit`. Not known: whether the Supervisor stops the app (its log would say so), whether the watchdog was involved, whether memory ran out on the 1 GB device.

### Evidence of 28 December 2026 (device, version 0.5.2)

Excerpts are reduced to what concerns this app; names of other apps and of entities are left
out on purpose.

Night run, app log: 766 minutes without a restart. RSS 11 MB after the start, up to 17.7 MB
while the places widget held lists, falling to 9.4 MB with the display off. The shutdown
before the power cycle is logged as it should be:

```
Display: on
Alive: uptime 760 min, RSS 9.8 MB, 1423484 loops
Stopped by signal 15 after 45994 s.
```

Start after the power cycle, app log: the usual start up to

```
Panel is running
Home Assistant: link to the Supervisor is open, waiting for the login prompt
Home Assistant: connected (version ...), watching 10 entities
Home Assistant: time zone ...
Home Assistant: energy dashboard has 6 source(s) the panel can show
```

and then nothing: no closing line, no heartbeat. The maintainer saw the first tab for a few
seconds, then the app was stopped. Supervisor log for the same start:

```
13:45:59.607 Phase 'application' starting 1 apps
13:46:06.587 Starting Docker app <this app> with version 0.5.2
13:46:07.523 [<this app>] Home Assistant WebSocket API proxy running
13:46:11.337 [<this app>] Home Assistant WebSocket API closed
13:46:14.158 ERROR App Pi Touch Display Light exited with non-zero exit code 137
```

There is no `Stopping` line for the app between its start and its end. Half an hour later,
within two seconds (14:15:19 to 14:15:21), three other apps exit with code 137, none of them
stopped by the Supervisor.

What this shows:

- Exit code 137 is SIGKILL. The app cannot catch it, which explains the missing closing line.
  A fault in the app's own code would show as 139 (segmentation fault) or 134 (abort).
- The Supervisor did not stop the app.
- The app died about four seconds after it had connected, while Home Assistant had just
  reached its running state and other apps were starting: the moment of highest memory load on
  a device with 1 GB RAM.

What is not shown yet: who sent the SIGKILL. The kernel's out-of-memory killer is the likely
sender (several unrelated apps killed at once later on fits it), and the maintainer shares that
view; the host log of the same minute would prove it (`Out of memory`, `Killed process`).
Until then this is a suspicion, and nothing in the app is changed on it. T-0034 makes the app
log the system's free memory, so that the next occurrence explains itself.

The earlier restarts of 27 December (two starts without a closing line) are consistent with
the same cause but are not proven to be it.

## Scope

Diagnosis first. A fix belongs to this ticket only if it is small; otherwise write a new ticket.

## Acceptance criteria

- [ ] The cause of the restarts is named, with the log lines that show it
- [ ] Either a fix is in place or a follow-up ticket describes it

## Verification

Needs the logs of the app and of the Supervisor from the device after a cold start and after a night of running.

## Log

- 2026-12-28 planner: BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).
- 2026-12-28 planner-fable: Logs of the night run and of a failed start after a power cycle evaluated, see Context. The app was killed with SIGKILL (exit code 137) four seconds after connecting, not stopped by the Supervisor; memory shortage at boot is suspected. BLOCKED: needs the host log of the minute of the kill (or the next occurrence with the diagnostics of T-0034) to prove who sent the SIGKILL. Still BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).

## Result


