---
id: T-0050
title: A scripted finger tests what a touch does, as a repeatable check
type: chore
state: done
tier: complex
created: 2026-12-29
updated: 2026-12-30
depends: [T-0063]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, docs/development/decisions.md, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/src/main.c, pi_touch_display_light/src/ui.c, pi_touch_display_light/src/ui_switch.c, pi_touch_display_light/src/ha.c, pi_touch_display_light/CMakeLists.txt, tools/check.py, tools/check/Dockerfile, tools/check/cases.json, tools/mock_ha.py, tools/test_app.py]
commits: [70a9519]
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

- [x] The release executable has the same size and the same symbols as before; the finger exists only in the test build
- [x] The cases run from `tools/check.py` and alone, and all pass on the app as it is
- [x] A fault is found: with the cancel on slide off removed in a throwaway copy, the matching case fails
- [x] `--valgrind` runs the cases marked for it without errors and without definite leaks
- [x] `python3 tools/check.py` passes with no limit raised; the Verification names how long the new step takes

## Verification

Run on the build machine (12 cores, WSL2, amd64), before and after the change:

- **Release unchanged.** The stripped executable of the image has 916304 bytes and the SHA-256 `9d556c32...c2b379` before and after; compiled once more from nothing out of the changed sources: the same. `nm` of the unstripped one: the same 3535 lines, none with "finger". The 17 pictures of `check.py render` are byte-identical. Budgets as before: 895 of 1010 KiB, no limit raised.
- **The cases.** 54, all pass, from `tools/check.py`, through `check.py touch` and with `tools/test_touch.py`. All of them always run; five are marked for valgrind as well.
- **Time.** The step takes about 53 s for all cases, eight side by side, plus some seconds to compile the test build when a source changed (the first time also a download of valgrind). A full `check.py` took 96 s with it.
- **Stable.** Two further runs, and two with 12 busy loops on the 12 cores (61 and 86 s, pauses of the main loop up to 0.8 s): all passed.
- **Faults are found**, each in a copy outside the repository. Without the removal of `PRESS_LOCK` in `ui_switch.c`: "slide off: a footer button, up", "..., to its neighbour" and "..., and back" fail (`service calls were ['homeassistant.toggle switch.mock_foot'], expected none`), and so does "long: acts, slides off, lets go early". Without the check for the dark display in `can_act`: two of the display cases fail. Without deleting the waiting timer in `switch_destroy`: "long: rebuilt while a button waits" fails at `timers`; valgrind alone does not see that one, because the late timer reaches the state of the new widget, not freed memory. Without `free(w->ui)` in `ptdl_ui_destroy`: "long: rebuilt again and again during a hold" passes normally and fails under valgrind, which names `ui.c:172` as the place of the lost blocks.
- **Valgrind.** `check.py touch --valgrind`: the five marked cases without an error and without a definite leak, 22 s. All 54 under valgrind once: the same, 68 s.

Not verified: the workflow on GitHub, where the step will take longer on fewer cores (estimated, not measured). The finger does not go through the touch device, evdev or the DRM call that switches the display; `off` and `on` are a copy of the rest of `screen_power`. Nothing here needs a try on the device: the released program is the same.

## Log

- 2026-12-30 wolkstein: draft -> ready. Written out by the planner; waits for T-0063, which changes tools/check.py too
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0050
- 2026-12-30 ticket-builder-complex: Decision: the finger is tools/check/touch/finger.c, outside src/, and is switched on by giving CMake its path in PTDL_FINGER (empty by default). Reason: the folder that is released holds no test code at all, and check.py goes on requiring that every file in src/ is compiled into the release
- 2026-12-30 ticket-builder-complex: Decision: the test build is an image of its own (tools/check/touch/Dockerfile) made from the build stage of the app's Dockerfile, with the same flags as the release plus -g for the app's files. Reason: LVGL is not compiled again, and what is tested is the code as it is released
- 2026-12-30 ticket-builder-complex: Decision: no log line for service calls in ha.c; the driver compares what the mock received. Reason: it sees what really goes out, and the app needs no second patch. The order counts; when a call came is expressed by steps of the script
- 2026-12-30 ticket-builder-complex: Decision: operations are words (down, move, up, tap, off, on, stall, reload, rebuild for destroy, mock, timers, shot, end). New: see and gone look for the text of a label, because a trip meter and a places widget send no calls and a finger that misses would otherwise pass; mock changes the mock at a moment of the script, in place of timers in the driver; timers now fails on a difference. The gap between two steps never gets shorter than written, so a busy machine does not turn into a wrong result
- 2026-12-30 ticket-builder-complex: Decision: all cases always run, eight at a time, about 53 s; no split needed. The five marked valgrind run in both ways. Reason: each case waits most of its time, so running side by side costs little; checked with all 12 cores kept busy by other processes
- 2026-12-30 ticket-builder-complex: Decision: places cases run with --demo and without any network; the driver refuses a panel with a places widget in any other mode. Reason: nothing may reach the real servers from a test
- 2026-12-30 ticket-builder-complex: Decision: tools/mock_ha.py got change, drop_clients and ignore_calls for tests, beside refuse_subscription, instead of a driver that replaces its functions
- 2026-12-30 ticket-builder-complex: Found: on a tab a slide off a button is also a scroll, which cancels the hold by itself; the flag PRESS_LOCK only decides in the footer. The cases on the tab are named so, the ones in the footer find the fault
- 2026-12-30 ticket-builder-complex: in_progress -> review. Scripted finger, 54 cases, step touch in check.py (about 53 s); release executable byte-identical
- 2026-12-30 wolkstein: finished ticket/T-0050 at 177d1ec0a0a8c138d293aed6ff79bdfe7e88081b
- 2026-12-30 planner-fable: review -> done. Reviewed by the planner: app changes read, full check and valgrind cases run

## Result

Built by ticket-builder-complex, reviewed by the planner on 30 December 2026: the changes to the app read in full (one call in `main.c`, one prototype in `ptdl.h`, both under `#ifdef PTDL_FINGER`, and the CMake option), the finger's code and the cases read in part; `python3 tools/check.py` run in the working tree: all steps pass, `touch` with 54 of 54 cases in 54 s, executable 895 of 1010 KiB as before; `python3 tools/check.py touch --valgrind` run: 5 of 5 without errors. Not repeated by the planner: the comparison of the executable's hash and symbols, and the four provoked faults (each found by a case, one only under valgrind, one only by the count of timers). Not verified: how long the step takes on GitHub. Noted for other tickets: on a tab a slide off a button is also a scroll and cancels by that alone, so T-0060 mostly concerns footer buttons; `check.py` uses the same Docker image names in every working tree, so two builders at once can test each other's build.
