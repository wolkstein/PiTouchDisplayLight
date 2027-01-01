---
id: T-0087
title: A failed switch-on of the display leaves the panel dark and deaf until the app restarts
type: bug
state: done
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0086]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/main.c]
commits: [7c21bdf]
functional_test: confirmed
---

## Goal

When the display is off and switching it on fails once, the app gives up on display power for
good while it still believes the display is off: nothing is drawn and no touch is taken until the
app is restarted.

## Context

Found by a read of the code (T-0082), traced, not reproduced; how often the call fails on the
device is not known.

`screen_power` in `main.c` returns false when `drmModeConnectorSetProperty` fails, before it
changes `ptdl_screen_off` and before it enables invalidation again. The main loop then sets
`power_fd = -1` ("give up after a failure"), so `screen_power` is never tried again. After a failed
switch-off that is right: the display stays on. After a failed switch-on `ptdl_screen_off` stays
true, every click handler returns early and invalidation stays disabled.

## Scope

1. In `main.c`: a failed switch-on does not end display power. While the display should be on and is
   not, the switch-on is tried again, at most once a second (a difference of `ptdl_uptime_ms()`, as
   `architecture.md` asks). The failure is logged once, and once more when a later try succeeds. A
   failed switch-off ends display power as today: the display then stays on. The switch-on after a
   reload and at the end of the loop take the same path.
2. Nothing for the test goes into the app. The failing path is tried with a harness outside the
   repository, see Verification.
3. A line under 0.7.6 in `CHANGELOG.md`; no new version.

Decided by the planner after the first builder stopped (it could not run `run_drm` here): retry by
time and not by detecting a touch, because it needs no second source of truth for "a touch came":
the loop already knows that the display should be on (`idle` is false) and is not.

## Acceptance criteria

- [x] After a switch-on that fails once, the display is switched on within about a second, and the panel draws and takes touches again
- [x] A switch-on that keeps failing writes its log line once, and is tried about once a second, not with every pass
- [x] A failed switch-off still ends display power, with its one log line
- [x] `python3 tools/check.py` passes

## Verification

`run_drm` needs a display, which is not there. The builder of T-0085 ran it all the same: the
unchanged `main.c` linked with a stub that replaces LVGL's DRM display through the linker's
`--wrap`. A copy of that harness is in `/home/wolke/ptdl-harness/` (`harness/stub.c`,
`harness/Dockerfile`, `run.py`; outside the repository, and it stays there). To build an image:
copy `pi_touch_display_light/CMakeLists.txt` and `src` into an empty folder and run
`docker build --build-context harness=<harness folder> -f <harness folder>/Dockerfile -t ptdl-power:new <that folder>`;
it needs the image `pi-touch-display-light:build` (`building.md`).

What the stub lacks for this ticket, to be added in a copy of it in the scratchpad:
- `power_init` reads `lv_display_get_driver_data(disp)` as `{ int fd; uint32_t conn_id; }`: the fake
  display needs such data with `fd >= 0`.
- Wrapped `drmModeObjectGetProperties`, `drmModeGetProperty`, `drmModeFreeProperty`,
  `drmModeFreeObjectProperties` that offer one property named `DPMS`, and a wrapped
  `drmModeConnectorSetProperty` that logs each call to stderr and fails as an environment variable
  says (the first switch-on; every switch-on; the first switch-off).
- A touch: an LVGL timer in the stub that calls `lv_display_trigger_activity` at a time given by an
  environment variable. Set `screen_off_minutes` to 1 in the options so that the display goes off.

Write into this section what was run and the log lines seen for each of the three criteria. If
the harness cannot be made to work, stop and report; do not hand in an untried change.

### Run by the builder (claude-builder)

The harness was extended in a copy; it lies in `/home/wolke/ptdl-harness/power/` (`stub.c`,
`Dockerfile`, `run_power.py`). In place of the timer that calls `lv_display_trigger_activity`, the stub
has a fake pointer device that taps the footer switch, so that "takes touches" shows as a service call
at the mock. Build an image as above, then `python3 -I run_power.py <checkout> <image>` (six runs side
by side, about 90 s, logs in `out/` beside it). "ms" is the time since the start, `screen_off_minutes`
is 1, the taps are at 65 s and 69 s.

Before the change (`main.c` of the branch start), one failed switch-on:
`65048 ms: set DPMS ON (try 1) -> FAIL`, `Display: switching on failed (Permission denied)`, no further
try, the tap at 69 s still finds `display_off=1`, no service call.

After the change:

- Fails once: `65023 ms: set DPMS ON (try 1) -> FAIL`,
  `Display: switching on failed (Permission denied), trying again`, `66023 ms: set DPMS ON (try 2) -> ok`,
  `Display: on, after 1 failed tries`, `66025 ms: frame drawn`, the tap at 69 s gives one
  `switch.mock_pump` toggle at the mock. The waking tap gives none.
- Keeps failing: tries at 65018, 66019, 67019 ... 79021 ms (1 s apart), one line
  `switching on failed`, one more try at the stop (79619 ms, no line), no service call.
- Failed switch-off: `60016 ms: set DPMS OFF (try 1) -> FAIL`, `Display: switching off failed
  (Permission denied)`, no further call; both taps toggle the switch.
- Also: without failures `Display: off` / `Display: on` as before; a layout saved with
  `screen_off_minutes` 0 while the display is off, with two failures (tries 64624, 65624, 66625 ms, then
  `on, after 2 failed tries`); a stop while the display is off switches it on.
- `python3 tools/check.py`: all steps PASS.

Not verified: real DRM and DPMS on the device, whether the call fails there at all, and a real touch.

## Functional test

- [x] With 0.7.6 the display goes off when idle and comes back on a touch, as before

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0087
- 2027-01-01 claude-builder-small: in_progress -> blocked. BLOCKED: Cannot try the failing path here, so no fix was written. run_drm (main.c) needs a DRM device: this environment has no /dev/dri, and --snapshot never reaches run_drm, so a scratch build where drmModeConnectorSetProperty fails once cannot be run. Code reading confirms the cause: screen_power returns false on a failed switch-on with ptdl_screen_off still true, and the loop sets power_fd = -1 (main.c:345), so nothing retries and every click handler returns early. Needed: a device or a test seam for run_drm, or the planner's decision on the design (proposed: on a failed switch-on keep power_fd, retry only after a touch detected by the inactive time dropping, log the failure once via a static flag cleared on success; switch-off failure keeps giving up).
- 2027-01-01 planner-fable: the builder was right to stop; the ticket said to try a failing call
  without saying how `run_drm` can run here. Scope and Verification rewritten: retry by time, and
  the harness of T-0085 as the way to try it. Tier raised to standard for the work on the harness.
- 2027-01-01 planner-fable: blocked -> in_progress. the ticket now says how the failing path is tried
- 2027-01-01 claude-builder: in_progress -> review. a failed switch-on is tried again once a second; tried with the harness in ptdl-harness/power
- 2027-01-01 wolkstein: finished ticket/T-0087 at 60090503b41eb99ee5427ec3dbc9de2a7cb63176
- 2027-01-01 planner-fable: reviewed. Read the change to `main.c` line by line: a failed switch-off
  ends display power inside `screen_power`; a failed switch-on is counted, logged once and tried
  again by the loop after a difference of 1000 ms; the loop no longer depends on `off_after`, so a
  layout saved with no switch-off time while the display is dark is covered. `python3
  tools/check.py` in the working tree: all nine steps PASS, touch 68 of 68. Repeated with the
  harness from `/home/wolke/ptdl-harness/power/`: a switch-on that always fails is tried once a
  second with one log line and no call at the mock; a failed switch-off is followed by no further
  try and both taps switch. Accepted.
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 1. The display goes off when idle and comes back on a touch; seen in the log of 0.7.6 too
- 2027-01-01 maintainer: functional test pending -> confirmed

## Result

A failed switch-on is tried again at most once a second and logged once; a failed switch-off
ends display power as before. Shown with the device loop linked against a fake display whose
DPMS call fails on demand, before and after the change. The harness is outside the repository.
Not shown: whether the call ever fails on the real display.
