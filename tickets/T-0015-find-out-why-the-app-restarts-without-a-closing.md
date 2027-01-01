---
id: T-0015
title: Find out why the app restarts without a closing log line
type: investigation
state: done
tier: standard
created: 2026-12-28
updated: 2027-01-01
depends: [T-0011, T-0007]
context: [pi_touch_display_light/src/main.c, pi_touch_display_light/src/ha.c, docs/development/architecture.md]
commits: [eadaf0c]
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

### Fourth start, power cycle of about 16:30, 28 December 2026 (version 0.5.3)

The third reboot above was recorded at 16:24; this is a later one. The maintainer's account:
touch tests at about 16:30, then a power cycle with the power bank switched off, everything
started again between 16:25 and 16:35. The display came up and was ready to use. The
maintainer left; late in the evening the app was stopped, with the watchdog switched on.

App log, the only start in it: `System: 974 MB RAM, 328 MB available`, a normal connection,
then

```
Alive: uptime 5 s, RSS 11.3 MB, system 325 MB free, 153 loops
```

and nothing after it: no line at 20 s, no closing line. The app log carries no time of day.

Supervisor log, sent from 16:42:47 to 23:02:55. Only the lines about this app and about the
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
six hours.

What this shows:

- The process of the only start in the app log ended, or stopped logging, between 5 and 20
  seconds after its start, without a closing line. If the app log holds only the last start of
  the container, the app was gone within 20 seconds of the start the maintainer saw. Free
  memory five seconds after the start was 325 MB, so the system was not short of memory at
  that moment.
- The Supervisor was started again at 16:42:47, minutes after the boot, and took it for a
  restart of itself (`Detected Supervisor restart`). In the Supervisor's source
  (`supervisor/core.py`, read on 28 December 2026) `Core.start()` returns right after that line
  and skips the phases `system`, `services` and `application`: from then on nothing started
  this app.
- From 16:42:53 on the watchdog did nothing for this app in six hours.

What is not shown:

- What happened between the boot and 16:42:47. The log of the Supervisor's first instance is
  not in what was sent, and the app log has no times.
- What ended the app. No closing line means it could not catch it (SIGKILL), or it hung; code
  137 would be expected to give an `exited with non-zero exit code` line at 16:42:52 as for the
  other three apps, and there is none.
- Why the Supervisor was started a second time.
- How the watchdog decides. The app ends with code 0 after a stop signal (`return 0` in
  `main.c`), which would make its container "stopped" and not "failed"; whether that is what
  happened here, and whether the watchdog ignores that state, is not known.

Evidence to get: the host log from 16:25 to 16:45 of that day, reduced to lines about memory
(`Out of memory`, `Killed process`), the Supervisor container and this app's container. T-0041
gives the app log a time of day and a record of earlier starts, so that the next occurrence
can be placed.

An automation in Home Assistant that starts the app when it is not running would cover every
case seen so far; it is a workaround and explains nothing.

### Addition by the maintainer, same evening

The power cycle may have been at 16:42 itself, so the Supervisor log may begin with that boot.
After it the display was in use for clearly more than 30 seconds: the maintainer scrolled
between the tabs and switched a light with a button, then left.

This contradicts the app log, which has the line at 5 s and no line at 20 s. So for this start
the app log is incomplete: the app ran on while nothing more reached the log. The app ignores
SIGPIPE (`signal(SIGPIPE, SIG_IGN)` in `main.c`), so when the other end of its standard output
goes away it keeps running and every later line is lost, the closing line included. For this
start a missing closing line therefore proves nothing about how the app ended.

Not shown: that the output was cut, and by what. A restart of the Supervisor or of the
container engine within the first 20 seconds of the app would fit the times (Supervisor start
at 16:42:47) and the three other apps found ended at 16:42:52, but nothing in hand shows it.
It also leaves open why the Supervisor took a boot for its own restart, and when and how the
app ended later. T-0041 records starts and stops in `/data`, which does not depend on the
standard output.

### The cause, shown on 1 January 2027 (version 0.7.4, read over SSH by the planner)

The maintainer found the app stopped in the morning, for the second night, with the watchdog
switched on and nothing in the app log. Only lines about this app, the kernel's memory handling
and the Supervisor itself are kept; other apps are not named.

The app's own record of runs (T-0041), printed at its start, lists five starts that have no stop
line before them, which is what a kill leaves:

```
2026-12-31 00:40:24 CET start 0.7.2
2026-12-31 06:24:01 CET start 0.7.4
2026-12-31 13:47:08 CET start 0.7.4
(the start of 19:04:26 on 31 December, whose log this is)
```

Its last lines before it vanished: steady, and the system far from short of memory.

```
00:44:26 Alive: uptime 340 min, RSS 10.9 MB, system 305 MB free, 636474 loops
00:54:26 Alive: uptime 350 min, RSS 10.9 MB, system 305 MB free, 655195 loops
```

The kernel log of the host has a burst of kills by the out-of-memory killer at each of these
times, 15 to 40 processes within a few seconds: 31 December 00:40, 06:23, 12:29, 19:03 and
1 January 00:57 (and a small one at 09:06). For the last one:

```
00:57:28.872 Out of memory: Killed process 30680 (docker-init) ...
00:57:28.913 kswapd0 invoked oom-killer: gfp_mask=0xcc0(GFP_KERNEL), order=0, oom_score_adj=0
             ... out_of_memory / balance_pgdat / kswapd / kthread
00:57:29.191 146178 total pagecache pages
00:57:29.230 Free swap  = 1520228kB   Total swap = 2097148kB
00:57:30.026 drm-rp1-dsi 1f00130000.dsi: [drm] rp1dsi: Command time (outvact): 11
```

The killed processes are mostly tiny (`docker-init`, supervising processes of containers, shells)
and system services of the host; the largest process, with 410 MB, is not touched. The display
line shows the console taking the display back, a second after the first kill. The app's process
is in none of the kernel's process tables printed after that moment.

Supervisor log for the same seconds:

```
00:57:27.313 [<this app>] Home Assistant WebSocket API closed
00:57:34.629 ERROR App Pi Touch Display Light exited with non-zero exit code 137
00:57:35.032 WARNING Watchdog found app Pi Touch Display Light is failed, restarting...
00:57:35.117 Stopping app_<this app> application
00:57:35.153 Cleaning app_<this app> application
00:57:36.702 Shutting down scheduled tasks
00:57:37.903 Closing Supervisor
00:57:54.975 Attaching to <this app's image> with version 0.7.4
00:57:56.043 Phase 'initialize' starting 0 apps
00:57:56.043 Detected Supervisor restart
00:57:56.454 Supervisor is up and running
```

The same sequence stands at 12:29 on 31 December (exit code 137, watchdog, `Closing Supervisor`
one second later, `Detected Supervisor restart`); the app stayed off until it was started by hand
at 13:47. At 00:40 and 06:23 the Supervisor survived and the watchdog brought the app back
within a minute, which is why those kills were not noticed.

Corrected the same day after reading all five bursts line by line: at 19:03 the Supervisor was
ended as well (`19:03:52 Closing Supervisor`), but before it had noticed the app. The Supervisor
that came back found the container ended with code 137 and its watchdog restarted the app
(`19:04:13 exited with non-zero exit code 137`, `19:04:14 Detected Supervisor restart`,
`19:04:23 Watchdog found app ... is failed, restarting...`). So a restart of the Supervisor alone
does not leave the app stopped. It stays stopped when the Supervisor is ended after its watchdog
has removed the container (`Cleaning ...`) and before it has started the new one: the Supervisor
that comes back then finds no failed container. That is the order at 12:29 and at 00:57.

The kernel's lists of kills are incomplete (`systemd-journald: Missed N kernel messages` in each
burst); at 00:40 and 12:29 no kill of a `docker-init` is in the log although the app ended with
code 137.

What this shows:

- **What ends the app:** the kernel's out-of-memory killer kills the init process of the app's
  container; the container ends with code 137 (SIGKILL), which the app cannot catch or log.
- **Not the app's memory:** 10.9 MB, unchanged over six hours, three minutes before the kill.
- **Not a real shortage:** at the moment of the kills 570 MB of page cache could have been given
  up and 1.5 GB of swap were free, and the app saw 305 MB available three minutes before.
- **Why the watchdog seems to do nothing:** it does act, within a second. But the same burst
  can end the Supervisor. When the watchdog has then already removed the container, the
  Supervisor that comes back finds nothing that failed and starts nothing (and `Core.start()`, as
  read on 28 December, starts no apps after a restart of the Supervisor). This is the case of 13:46 and of 16:42 on 28 December as well, as far as their
  lines go.
- **Not an idle timeout:** nothing stops the app after inactivity. The Supervisor has no
  `Stopping` line for it that is not part of the watchdog's restart.

The likely mechanism, from the kernel's settings (read, not tried): the kill is called from
`kswapd`, which the kernel does only in its multi-generation page reclaim, when it finds no memory
older than `min_ttl_ms` in a memory node; it then kills although memory could be freed. On this
device: Home Assistant OS 18.5, kernel 6.18.59, `lru_gen` enabled (`0x0003`), `min_ttl_ms` 4, and
the kernel command line `numa=fake=4`, which cuts the 1 GB into four nodes of 256 MB, each with
its own reclaim. That a node of 256 MB runs into this under a short burst of load is plausible;
that this is what happens is not shown. Not explained either: what makes the bursts, which came
about every six hours (00:40, 06:23, 12:29, 19:03, 00:57).

What is ruled out, and how: a fault of the app (exit code 137, no 139 or 134; its memory); a stop
by the Supervisor for inactivity (its log); a watchdog that is switched off or does not see the
app (it reacts within a second).

What can be done is not in the app and is in T-0080.

## Scope

Diagnosis first. A fix belongs to this ticket only if it is small; otherwise write a new ticket.

## Acceptance criteria

- [x] The cause of the restarts is named, with the log lines that show it
- [x] Either a fix is in place or a follow-up ticket describes it

## Verification

Needs the logs of the app and of the Supervisor from the device after a cold start and after a night of running.

## Log

- 2026-12-28 planner: BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).
- 2026-12-28 planner-fable: Logs of the night run and of a failed start after a power cycle evaluated, see Context. The app was killed with SIGKILL (exit code 137) four seconds after connecting, not stopped by the Supervisor; memory shortage at boot is suspected. BLOCKED: needs the host log of the minute of the kill (or the next occurrence with the diagnostics of T-0034) to prove who sent the SIGKILL. Still BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).
- 2026-12-28 planner-fable: Second power cycle and the device's memory and swap figures recorded in Context. One kill is explained (restart of the Supervisor during boot), the one of 13:46 is not. BLOCKED: needs a cold start with version 0.5.3, whose log shows the free memory in the first seconds, or the host log of a kill. Still BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).
- 2026-12-28 planner-fable: Third reboot recorded in Context: with 2 GB swap the app was off after the boot and its log shows no start attempt. BLOCKED: needs the Supervisor log of that boot (phase 'application', lines for this app, a restart of the Supervisor). Still BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).
- 2026-12-28 wolkstein: Supervisor log of the third boot evaluated, see Context: the Supervisor logged 'Detected Supervisor restart' and skipped the phase that starts the apps; the app had ended with code 0, so the watchdog did not act. BLOCKED: needs the host log of that boot (was the Supervisor started twice?) and the maintainer's answer on when the app log's start happened. Still BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).
- 2026-12-28 wolkstein: Correction: the Supervisor log from 16:42 belongs to a fourth start (power cycle of about 16:30), not to the third reboot. The maintainer saw the app come up at that boot; its log ends 5 to 20 s after the start without a closing line. Context rewritten accordingly. BLOCKED: needs the host log of 16:25 to 16:45, or the next occurrence with the times of T-0041. Still BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).
- 2026-12-28 wolkstein: Maintainer: after the power cycle (possibly at 16:42) the display was used for more than 30 s, tabs and a light button. The app log lacks the 20 s line, so it is incomplete for this start; the app ignores SIGPIPE and runs on silently when its output is gone. Still BLOCKED: needs the host log of 16:25 to 16:50, or the next occurrence with T-0041 in place. Still BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).
- 2026-12-30 planner-fable: Planner, 30 December 2026: read over SSH. The host has been up since about 16:41 on 28 December (uptime 1 day 21 h at 14:02), so the boot in question is the current one. The app's lines in the host journal and through the Supervisor reach back only about a hundred lines (to 23:24 on 29 December); the Supervisor log holds 379 lines, all of 30 December. What ended the app on 28 December is not in what can be read this way. Since the update to 0.6.0 the app has run about 34 hours without a restart. Still BLOCKED: waiting for the app log and the Supervisor log from the maintainer's device (after a power cycle and after running overnight).
- 2027-01-01 planner-fable: cause shown with the kernel log, the Supervisor log and the app's
  record of runs, all read over SSH, see "The cause, shown on 1 January 2027". Follow-up: T-0080.
- 2027-01-01 planner-fable: blocked -> in_progress
- 2027-01-01 planner-fable: in_progress -> review
- 2027-01-01 wolkstein: the maintainer accepts the finding and closes the ticket.
- 2027-01-01 wolkstein: review -> done

## Result

The cause is named with its log lines: the out-of-memory killer of the host's kernel ends the app's container with SIGKILL, which the app can neither catch nor log. The app stays stopped when the same burst ends the Supervisor between the watchdog's removal of the old container and the start of the new one. The app's memory is not the cause. Nothing was changed in the app. Why the kernel kills although memory is free is a suspicion and is followed in T-0080, with a net in place on the device and a trial running; the documentation describes the case since 0.7.5 (T-0081).
