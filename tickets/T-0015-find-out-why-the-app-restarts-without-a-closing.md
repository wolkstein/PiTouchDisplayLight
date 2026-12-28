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

### Second power cycle, 28 December 2026, 15:21 (version 0.5.2)

Fewer apps started at boot this time. The app log holds a start of one line only, followed by
a complete start that kept running:

```
Pi Touch Display Light 0.5.2 (process 7)
Pi Touch Display Light 0.5.2 (process 6)
...
Alive: uptime 1 min, RSS 11.4 MB, 1867 loops
```

Supervisor log: the Supervisor itself was shut down by force in the middle of its start and
came up again 13 seconds later; it then found the app's container ended with code 137 and
started it again.

```
15:21:54.648 WARNING Supervisor startup cancelled
15:21:59.365 WARNING Stage 1: Force Shutdown!
15:22:12.524 Initializing Supervisor setup
15:22:16.698 ERROR App Pi Touch Display Light exited with non-zero exit code 137
15:22:31.488 Starting Docker app <this app> with version 0.5.2
```

So this kill is explained: the app's first start fell into a restart of the Supervisor during
boot. The maintainer confirms that Home Assistant restarted during that boot; nothing of it
was visible on the display. The kill of 13:46 is a different case: no restart of the
Supervisor in the log, and the app stayed stopped afterwards.

### The device's memory, same day

Version 0.5.3 in quiet operation: `System: 974 MB RAM, 368 MB available`, and five seconds
later `system 352 MB free`. The device has 1 GB of swap on its data partition, of which about
480 MB were in use in quiet operation, with swappiness 1 (the kernel swaps only when it has
to). The system therefore needs more than its RAM even when idle, which makes a shortage
during boot plausible; how full the swap was at 13:46 is not known. The maintainer raised the
swap to 2 GB and took apps out of the start at boot. The Supervisor's watchdog for the app
would have restarted it at 13:46.

Next evidence to look for after a cold start: the lines at 5 and 20 seconds with `system N MB
free`, the used swap (`/proc/swaps`), and code 137 without a `Stopping` line in the
Supervisor log.

### Third reboot, 28 December 2026, evening (version 0.5.3, swap raised to 2 GB)

The maintainer rebooted the host to apply the larger swap. The app log of the run before ends
properly, after eleven quiet minutes with 352 to 394 MB of the system free:

```
Alive: uptime 10 min, RSS 10.8 MB, system 393 MB free, 18706 loops
Stopped by signal 15 after 667 s.
```

After the reboot the app was off, although it is set to start at boot. Its log holds no new
start line, which a started and killed app would have left. This points to a third case: the
Supervisor did not start the app at all after this boot. It is not shown yet; the Supervisor
log of that boot has not been looked at. What it should answer: how many apps the phase
`application` started, whether there is a `Starting Docker app` line for this app, whether the
Supervisor restarted itself during boot again, and whether Home Assistant reached its running
state in time.

If the app is not started at boot, neither more swap nor the Supervisor's watchdog helps (the
watchdog restarts an app that ended, it does not start one that never ran); an automation in
Home Assistant that starts the app when Home Assistant has started would.

### Supervisor log of the third boot, 28 December 2026, 16:42 (version 0.5.3)

The maintainer found the app stopped late in the evening, with the watchdog switched on, and
sent the Supervisor log from 16:42:47 to 23:02:55. Only the lines about this app and about the
Supervisor itself are kept here:

```
16:42:47.298 Initializing Supervisor setup
16:42:52.911 Found 7 installed apps
16:42:53.213 Attaching to <this app> with version 0.5.3
16:42:53.934 Phase 'initialize' starting 0 apps
16:42:53.934 Detected Supervisor restart
16:42:54.163 Supervisor is up and running
```

Three other apps are reported at 16:42:52 as exited with codes 137, 137 and 128; one of them is
restarted by the watchdog ten seconds later. For this app there is no `exited` line, no
`Starting Docker app`, no `Stopping`, no watchdog line and no WebSocket proxy line in the whole
six hours. There is no `Phase 'application'` line at all.

What this shows:

- The Supervisor did not start the app after this boot. This confirms the third case.
- The reason is in the log: `Detected Supervisor restart`. In the Supervisor's source
  (`supervisor/core.py`, read on 28 December 2026) `Core.start()` returns right after that line
  and skips the phases `system`, `services` and `application`. The line is logged when the
  kernel's boot id equals the one the Supervisor stored last, and the Supervisor stores it at
  the end of a complete start and when it is stopped.
- The app ends with code 0 after a stop signal (`return 0` in `main.c`), so its container was
  "stopped", not "failed". That fits the missing `exited with non-zero exit code` line, and it
  fits that the watchdog left it alone while it restarted an app that had ended with 137.

What is not shown:

- Why the Supervisor took a host reboot for its own restart. The suspicion: as at 15:21, the
  Supervisor was started twice during this boot, and the first instance stored the boot id
  when it was stopped, before it had started any app. The log begins with the second instance,
  so the first is not in it. The host log of that boot would show it (two starts of the
  Supervisor container).
- That the watchdog never restarts an app that ended with code 0 in this situation. It was read
  from the log, not from the Supervisor's code.

App log sent with it: one start of 0.5.3 with `System: 974 MB RAM, 328 MB available`, a normal
connection, `Alive: uptime 5 s, RSS 11.3 MB, system 325 MB free, 153 loops`, and then nothing.
The Supervisor log has no start of the app between 16:42 and 23:02, so when this start happened
and whether the app was still running when the log was copied is not known; the maintainer is
asked.

Consequence, not built: this case is outside the app. An automation in Home Assistant that
starts the app when Home Assistant has started would cover it, and would also cover the kill at
13:46. Whether the app should end with a non-zero code after a stop signal, so that the
watchdog treats it as failed, is not decided; it would also restart the app after a wanted
stop, unless the Supervisor's own stop is told apart.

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
- 2026-12-28 planner-fable: Second power cycle and the device's memory and swap figures recorded in Context. One kill is explained (restart of the Supervisor during boot), the one of 13:46 is not. BLOCKED: needs a cold start with version 0.5.3, whose log shows the free memory in the first seconds, or the host log of a kill. Still BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).
- 2026-12-28 planner-fable: Third reboot recorded in Context: with 2 GB swap the app was off after the boot and its log shows no start attempt. BLOCKED: needs the Supervisor log of that boot (phase 'application', lines for this app, a restart of the Supervisor). Still BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).
- 2026-12-28 wolkstein: Supervisor log of the third boot evaluated, see Context: the Supervisor logged 'Detected Supervisor restart' and skipped the phase that starts the apps; the app had ended with code 0, so the watchdog did not act. BLOCKED: needs the host log of that boot (was the Supervisor started twice?) and the maintainer's answer on when the app log's start happened. Still BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).

## Result


