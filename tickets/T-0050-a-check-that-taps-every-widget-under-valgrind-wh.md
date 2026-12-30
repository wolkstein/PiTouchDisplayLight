---
id: T-0050
title: A scripted finger tests what a touch does, as a repeatable check
type: chore
state: in_progress
tier: complex
created: 2026-12-29
updated: 2026-12-30
depends: [T-0063]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, docs/development/decisions.md, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/src/main.c, pi_touch_display_light/src/ui.c, pi_touch_display_light/src/ui_switch.c, pi_touch_display_light/src/ha.c, pi_touch_display_light/CMakeLists.txt, tools/check.py, tools/check/Dockerfile, tools/check/cases.json, tools/mock_ha.py, tools/test_app.py]
commits: []
---

## Goal

No check moves a finger. What a touch does (a hold that completes or is cancelled, a tap, a slide off a button, a scroll, a touch while the layout is rebuilt) was tried twice with a throwaway build, by the builders of T-0032 and T-0057, and thrown away both times. Make it a repeatable part of the repository: a scripted finger that drives the real touch handling of LVGL, and cases that say what must and must not be sent to Home Assistant. This raises what an agent can verify itself, and so lowers what depends on the maintainer's try on the display. Asked for by the maintainer on 30 December 2026.

## Context

- The builder of T-0057 made this outside the repository; it may still lie in `/tmp/claude-1000/s/536907438815/scratchpad/finger/` (`patch.py`, `drive.py`, `Dockerfile`, `run_all.txt`). Read it if it is there; this ticket describes it in case it is not.
  - A patch to `main.c` added, in snapshot mode, an LVGL pointer device whose read callback returns a position and pressed or released from variables, and a small script read from an environment variable: steps separated by `;`, each `<ms> <op> [args]`, run when the time since the start is reached, while the loop calls `ptdl_ha_poll()` and `lv_timer_handler()` every 5 ms. Operations: `p X Y` (finger down at, or moved to), `r` (released), `stall MS` (the main loop sleeps), `reload` (as after a save in the editor), `destroy` (the UI destroyed and created again), `off` and `on` (the display as `screen_power` leaves it, `on` followed by `lv_indev_wait_release`), `shot NAME` (a picture), `timers` (logs the number of LVGL timers and animations), `end`.
  - A patch to `ptdl_ha_activate` in `ha.c` logged every service call with the time.
  - A driver in Python started the mock Home Assistant (`tools/mock_ha.py`) with options per case (answer or not, change the state from elsewhere after a time, change only attributes, drop the connection), ran the app in a container with a layout of switches with and without hold time on a tab and in the footer, and compared the service calls that arrived with those expected. 38 cases, among them: full hold; early release; short tap; taps in a row; slide off and back; slide onto a button; a small move that stays; scroll inside the button; swipe the tab; footer hold; a push button; hold above the limit; display off while held; a waking touch that is held; reload while held and after the act; main loop stalls with the finger lifted and with it down; the state changes elsewhere during a hold; connection lost; hold twice. Three longer ones ran under valgrind.
- The builder of T-0032 covered the tap handlers and timers of the trip meter and of places in the same way once: click, short click, long press, repeat and release sent to every clickable object while the layout was saved every few seconds, under valgrind, with `--demo` and with the mock.
- Rule 1 (simplicity, low memory): the release executable should not carry test code. `main.c` already has the test aids `--press` and `--states` in snapshot mode, and `PTDL_TEST_HOLD`; the executable is 895 of 1010 KiB.
- `tools/check.py` builds the app in a container and has steps; `tools/check/Dockerfile` is the test container. The script of the finger depends on pixel positions, so the layouts of the cases must be fixed files.

## Scope

1. The scripted finger as a test aid of the app, compiled only into a test build (a CMake option, off by default; the release executable must not grow by a byte: show it). Its code in a file of its own, not in `main.c` beyond the call. The script as described above; choose the names, document the operations.
2. The service call log line only in the test build, or use what the mock receives: decide and say why.
3. A driver `tools/test_touch.py` with the cases as data (name, layout, script, mock options, expected service calls), using `tools/mock_ha.py`. Take over the cases of T-0057 as far as they can be reconstructed, and add for the trip meter and places: tap every button of a trip widget and of a places widget, and a reload while a places list is open. A case fails when the calls differ from those expected or the app does not exit with 0.
4. `python3 tools/check.py` runs it as a step `touch` in a full run (not with `--quick`), and `python3 tools/check.py touch [--valgrind] [CASE]` runs it alone; with `--valgrind` any error or definite leak fails. Say how long the step takes; if the whole takes more than about three minutes, split it into the cases that always run and those that run only when asked for, and say which.
5. `docs/development/building.md` describes the step, the script language and how to add a case; `architecture.md` names the new files.

Not in scope: changing how a touch behaves (T-0060 and T-0061 are about that; a case may document today's behaviour and say so); the real touch device; pictures.

## Acceptance criteria

- [ ] The release executable has the same size and the same symbols as before; the finger exists only in the test build
- [ ] The cases run from `tools/check.py` and alone, and all pass on the app as it is
- [ ] A fault is found: with the cancel on slide off removed in a throwaway copy, the matching case fails
- [ ] `--valgrind` runs the cases marked for it without errors and without definite leaks
- [ ] `python3 tools/check.py` passes with no limit raised; the Verification names how long the new step takes

## Verification

_To be filled in after the work._

## Log

- 2026-12-30 wolkstein: draft -> ready. Written out by the planner; waits for T-0063, which changes tools/check.py too
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0050

## Result

