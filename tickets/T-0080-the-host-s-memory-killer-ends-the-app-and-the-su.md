---
id: T-0080
title: The host's memory killer ends the app and the Supervisor: what can be done outside the app
type: investigation
state: draft
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: []
commits: []
---

## Goal

T-0015 showed why the app is found stopped: the kernel's out-of-memory killer of the host ends
the app's container in a burst that also ends the Supervisor, and the Supervisor that comes back
starts no apps. Nothing of this is in the app. This ticket holds what can be done about it, in
the order in which it should be tried, and what the documentation should say to a user who meets
the same.

## Context

The evidence and the likely mechanism are in T-0015, "The cause, shown on 1 January 2027". In
short: Raspberry Pi 5 with 1 GB, Home Assistant OS 18.5, kernel 6.18.59; bursts of kills about
every six hours although page cache and swap are free; the kill is called from `kswapd`, which
points to the kernel's multi-generation reclaim (`lru_gen`, `min_ttl_ms` 4) together with
`numa=fake=4`.

Every change on the maintainer's device needs the maintainer's approval for that step, and a
backup first. Nothing of the device's configuration goes into the repository.

## System load monitoring

The name under which the maintainer and the planner look at this over the coming days. In a
session, "system load monitoring" means this short routine and one line in the table below,
nothing more, so that it does not fill the session:

1. On the device, reading only: the uptime of the host (a restart ends the trial), the value of
   `/sys/kernel/mm/lru_gen/min_ttl_ms`, the times of the bursts in the kernel log since the last
   look (`ha host logs --identifier kernel`, lines `Killed process`, counted per minute), and the
   state of the app.
2. From the app's log: the starts without a stop line before them, in its record of runs.
3. One line in the table. A burst, or the app found stopped, is said to the maintainer at once;
   everything else is one sentence.

| Look | Host up since | `min_ttl_ms` | Bursts since the last look | App |
|---|---|---|---|---|
| 1 Jan 2027, 10:22 | 30 Dec 18:21 | 0 (set now, was 4) | start of the trial; before it: 31 Dec 00:40, 06:23, 12:29, 19:03, 1 Jan 00:57, 09:06 | running (started by the automation at 09:50) |

If a burst comes although `min_ttl_ms` is 0: next is a finer record of the host's memory, every few
seconds and for each of the four memory nodes, over some hours, to see what grows in the minute
before a burst; and after that the trial with `numa=fake=1`.

The maintainer's thought on what makes the bursts (1 January 2027): more sensors have been running
for some days, and messages of different intervals may fall together at times, like waves that
add up. What speaks against messages alone: the distances between the bursts vary by half an hour
(5:43, 6:06, 6:34, 5:54 h), a state change is a few hundred bytes, and the app saw 305 MB
available three minutes before a burst. What it may well explain: a higher base load of Home
Assistant Core, so that an occasion that used to pass now ends in a burst. The Supervisor log is
quiet in the five minutes before four of the six bursts. Not shown either way.

## Scope

To be decided with the maintainer. Thinkable, from the least to the most invasive:

1. **A net that explains nothing:** an automation in Home Assistant that starts the app when it
   is not running (after a start of Home Assistant and every few minutes). It covers every case
   seen so far. Describe it in `DOCS.md`, under "When something does not work", with the signs:
   the app is stopped, its log ends without a closing line, the Supervisor log says exit code 137.
2. **Find what makes the bursts:** what runs about every six hours. The app log's `system N MB
   free` line every ten minutes is too coarse; a look at the host at the time of a burst is needed.
3. **A trial on the host, as a guess until its effect is confirmed:** `min_ttl_ms` set to 0 (holds
   until the next boot), then a few days of watching the kernel log for bursts. If they stop, the
   mechanism is shown.
4. **Report it where it belongs:** an issue for Home Assistant OS, with the kernel lines, if the
   trial confirms the mechanism. The maintainer files it.

Not in scope: anything in the app that tries to survive or to hide the kill. The app cannot catch
SIGKILL, and lowering its own chance of being chosen needs a privilege the security rating
forbids.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Functional test

_To be written with the plan._

## Log

- 2027-01-01 planner-fable: drafted from the findings of T-0015.
- 2027-01-01 planner-fable: step 1 is in place on the maintainer's device, with the maintainer's
  approval for it: the Supervisor integration's sensor that says whether the app runs was
  enabled (it is disabled by default), and an automation starts the app with the action
  `hassio.addon_start` when that sensor has been off for two minutes, when Home Assistant starts,
  and every ten minutes, each time only if the sensor says off. Tried once: the app was stopped
  since the kill of the night; the automation fired at the next ten-minute mark and the app was
  running two seconds later. Open from step 1: the part for `DOCS.md`.
- 2027-01-01 planner-fable: the maintainer asks whether the last update of Home Assistant Core
  (30 December) is connected. What is in hand speaks against it as the cause: kills of several
  apps at once with code 137 are recorded in T-0015 for 28 December, before that update; and the
  kill is decided by the kernel of the host, which the Core container does not change. Not
  ruled out: that Core, the largest process by far (410 MB), needs more memory since the update
  and so brings the bursts about more often. To compare: its memory use over some days.
- 2027-01-01 planner-fable: step 3 tried with the maintainer's approval and not done: from the
  SSH app `/sys/kernel/mm/lru_gen/min_ttl_ms` cannot be written (`Read-only file system`); the
  value is still 4. The app's container has `/sys` read-only, which is its protection and is not
  worked around. It needs a shell of the host itself, which is the maintainer's to open.
- 2027-01-01 planner-fable: where `numa=fake=4` comes from. It is not in `cmdline.txt`: in
  `/proc/cmdline` it stands among the entries the Raspberry Pi firmware puts in front
  (`numa_policy=interleave`, `numa=fake=4`, `iommu_dma_numa_policy=interleave`), before the part
  from `cmdline.txt` (from `zram.enabled=1` on). So it is a default of Raspberry Pi, not a
  decision of the Home Assistant OS maintainers. Its origin, as far as it could be read: a kernel
  patch "NUMA emulation for arm64" of June 2024 by an Igalia engineer, made for speed on the
  Pi 5 (claimed up to 6 % single-core and 18 % multi-core in Geekbench 6). It fixes no fault, so
  switching it off should bring back none; it costs that gain. Nothing found that speaks of
  devices with 1 GB, of out-of-memory kills or of `kswapd` in connection with it; the patch
  discussion itself could not be read. An entry `numa=fake=1` at the end of `cmdline.txt` should
  override the firmware's; not tried.
- 2027-01-01 planner-fable: step 3 is running, as a guess until its effect is seen. The maintainer
  switched the protection mode of the SSH app off for it; `/sys` was made writable inside that
  app's container for the one write and read-only again. `min_ttl_ms` is 0 since 10:22 on
  1 January 2027 (it was 4) and stays so until the host is started again. Bursts logged before:
  31 December 00:40, 06:23, 12:29, 19:03; 1 January 00:57 and 09:06, so one about every six hours.
  To compare: the kernel log after a night, better after two or three days, with no restart of
  the host in between. No burst in that time speaks for the mechanism; one burst refutes that
  this setting alone is the cause. The boot partition is visible from the app as a device
  (`hassos-boot`) and not mounted; nothing was done with it.
- 2027-01-01 planner-fable: Home Assistant OS 19.0 is offered. Its release notes name nothing about
  the OOM killer, swap, MGLRU, NUMA or the boot arguments. For the Raspberry Pi they bring kernel
  6.18.65 (from 6.18.59, same series), a newer bootloader and firmware, and Docker 29.10.2. The
  update restarts the host, which ends the trial with `min_ttl_ms` 0 and changes kernel and
  firmware at once: note the state of the trial before it, and whether `numa=fake` and `min_ttl_ms`
  are as before after it.
- 2027-01-01 planner-fable: the maintainer saw that another app with the watchdog switched on was
  also left stopped. So the gap is not this app's: the Supervisor's watchdog misses a container
  that dies while the Supervisor itself is down, and does not look for such containers when it
  comes back. That is a point for an issue at the Supervisor (to be filed by the maintainer), not
  for a change in this app. Not yet checked against the Supervisor's source.

## Result
