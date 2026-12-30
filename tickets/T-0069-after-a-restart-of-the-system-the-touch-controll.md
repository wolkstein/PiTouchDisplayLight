---
id: T-0069
title: After a system restart the touch controller is missing and the panel takes no touch
type: bug
state: done
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [pi_touch_display_light/DOCS.md]
commits: [d538baa]
---

## Goal

After a restart of the whole system the panel showed its picture but took no touch (GitHub
issue #2, reported with 0.7.0). Find out why the touch controller was missing, and decide what
the app can do about it: today it looks for the touch device once at its start and then runs
without input until it is restarted.

## Context

What was read from the device on 2026-12-30, about ten minutes after the restart (planner, read
only):

- The app started twice after the restart and logged both times the five input devices
  `pwr_button` and the four `vc4-hdmi` ones, then
  `WARNING: no touch device found, display runs without input`. In the two starts before the
  restart the list had a sixth line:
  `/dev/input/event5: "11-005d Goodix Capacitive TouchScreen" [multitouch]`. Same version of the
  app (0.7.0) before and after, so the app's version is not the cause.
- The kernel had no input device for the touch controller at all (`/proc/bus/input/devices`
  lists the same five). The I2C device `11-005d` (name `gt911`) exists, the driver `Goodix-TS`
  is loaded, but the device has no `driver` link: the driver is not bound to it.
- Why the binding failed is not known. The kernel log no longer held the messages of the first
  minute: at 61 s after the start the kernel ran out of memory several times in a row
  (`kswapd3 invoked oom-killer`, global, 974 MB RAM) and the process tables it printed filled
  the log. The memory shortage came from other containers that started at the same time; the
  app itself used 11 MB.
- The editor has no part in this: it does not touch input devices.

So the evidence says: the fault is below the app, in the system's start. Not shown: whether the
shortage of memory is the reason the driver did not bind, or whether the two only happened in
the same start. Not tried: whether the controller comes back with another restart.

The app's side: `main.c` logs the warning near line 330 after one look at `/dev/input`. A touch
device that appears later is not noticed.

## Scope

To be decided when this is planned, after the open questions in the log are answered:

- Evidence first: the kernel messages of the touch controller from a start in which it is
  missing (read early, before the log is overwritten), and how often it happens.
- Possibly: the app looks again for a touch device from time to time while it has none, and
  says so in the log when it finds one. This helps only if the device appears late, not if the
  driver never binds.
- Possibly: a line in `DOCS.md` on what to do when the panel shows a picture but takes no touch.

Not part of it: changing the operating system.

## Acceptance criteria

- [x] The cause of the missing touch is shown by evidence
- [x] The documentation says how to recognise the case and what helps

## Verification

The kernel lines were read from the host's journal for the start without touch and for two
starts with touch (see the log). The paragraph in `DOCS.md` was written with T-0073 and
compared with these lines by the planner. Not tried: binding the driver again by hand.

## Functional test

_None: the fault cannot be provoked._

## Log

- 2026-12-30 planner-fable: drafted from GitHub issue #2 and a read-only look at the device.
  Open questions for the maintainer: does touch come back after one more restart; was this the
  first time; was the restart a cold start (power) or a restart from Home Assistant.
- 2026-12-30 planner-fable: a restart of the app alone (the update to 0.7.1, same start of the
  system) did not bring the touch back; the option `touch_device` was empty, so the layout and
  the options have no part in it. After the maintainer cut the power and started the system
  again, the app's log shows the sixth device again and
  `Touch: /dev/input/event5 11-005d Goodix Capacitive TouchScreen`. So: seen in one start of
  the system, gone with the next cold start, cause still not shown. The kernel messages of the
  failed start could not be read. The maintainer also saw Home Assistant start twice in the
  failed start, which fits the shortage of memory.
- 2026-12-30 maintainer: nothing of this goes into the app (no rights to load or bind drivers).
  A repair by hand, if it happens again, through a root shell on the host:
  `echo 11-005d > /sys/bus/i2c/drivers/Goodix-TS/bind`, then restart the app; not tried yet.
  Whether it works, or what the kernel says when it fails, is the missing evidence.
- 2026-12-30 planner-fable: the cause is shown. The host's journal keeps the kernel messages of
  earlier starts (`ha host logs --identifier kernel --boot -N`), also when the kernel's own
  buffer is overwritten. In the start without touch (a restart from Home Assistant), half a
  second after the kernel started:
  `Goodix-TS 11-005d: Error reading 1 bytes from 0x8140: -121` (twice),
  `Goodix-TS 11-005d: I2C communication failure: -121`,
  `Goodix-TS 11-005d: probe with driver Goodix-TS failed with error -121`.
  In the two starts after it (one after cutting the power, one more restart from Home
  Assistant) the same place reads `Goodix-TS 11-005d: ID 911, version: 1060` and the input
  device is created. So the touch controller did not answer on the I2C bus when the driver
  asked, and the kernel does not ask again. Why it did not answer is not shown; one of two
  restarts from Home Assistant failed, one did not.
  The shortage of memory is not the cause: it came a minute later, and it came in all three
  starts, with and without touch. It is a finding of its own about the system (1 GB RAM), not
  about the app.
  What is left for the app: nothing in the code helps, since no input device ever appears.
  A paragraph in `DOCS.md` would: the log line `no touch device found`, the kernel lines to
  look for, and that a restart of the system brings the touch back. The repair by hand
  (binding the driver again) is still untried.
- 2026-12-30 planner-fable: draft -> ready
- 2026-12-30 planner-fable: ready -> in_progress
- 2026-12-30 planner-fable: in_progress -> review
- 2026-12-30 planner-fable: review -> done

## Result

The touch was missing because the touch controller did not answer the kernel's driver in that start of the system (`Goodix-TS 11-005d: probe with driver Goodix-TS failed with error -121`); the app only reported that no touch device existed. Nothing in the app was changed. `DOCS.md` has a part "When something does not work" since 0.7.2 (T-0073) that names the log lines and the remedy, a restart of the whole system.
