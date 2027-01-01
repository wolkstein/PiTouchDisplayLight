---
id: T-0092
title: The app is checked with a sanitizer build on GitHub (memory faults, undefined behaviour)
type: feature
state: done
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/decisions.md, docs/development/building.md, tools/check.py, tools/test_touch.py, tools/check/touch/Dockerfile, pi_touch_display_light/Dockerfile, pi_touch_display_light/CMakeLists.txt, .github/workflows/check.yaml]
commits: [4baaab2]
functional_test: confirmed
---

## Goal

The app is also built with AddressSanitizer and UndefinedBehaviorSanitizer, and the checks that
run it without a display (the renders and the scripted finger) are run with that build, on GitHub
with every push that changes the app or the tools. A write outside a buffer, a use after free or
an undefined cast then fails the check at the moment it happens, with file and line.

## Context

- Decided by the maintainer on 2027-01-01: three kinds of automatic check are set up on GitHub, a
  build with sanitizers (T-0092), static analysis (T-0096) and fuzzing (T-0097). The repository is
  public, so the standard runners cost nothing. The workflow in Claude Code keeps priority: the
  checks add to `tools/check.py`, they replace nothing.
- Why: the read of the whole code (T-0082) found by reading what a machine could have found, for
  example writes to freed labels (T-0088) and undefined casts (T-0091).
- What no such check finds: the wrap of the clock (T-0085) and faults of logic; those need cases.
- The release image stays as it is: Alpine with musl, built by `.github/workflows/image.yaml` on a
  push that changes `pi_touch_display_light/**`. Nothing under that folder should change for these
  checks, so that they cause no new image; if a change there cannot be avoided, stop and report.
- Today: the build uses `-Wall -Wextra` and `tools/check.py` fails on a warning; the touch test can
  run its marked cases under valgrind by hand (`tools/check.py touch --valgrind`);
  `.github/workflows/check.yaml` runs `python3 tools/check.py` on `ubuntu-24.04` with a limit of 20
  minutes.
- The sanitizers need glibc or clang; the musl of Alpine does not carry them. So this is a second
  test image on another base (Debian or Ubuntu), never released. The app's sources and its
  `CMakeLists.txt` are used as they are; the flags come in through `CMAKE_C_FLAGS` and the linker
  flags on the command line.
- LVGL is part of the build. Instrumenting it too finds more (an object of LVGL used after its
  deletion is then seen inside LVGL), and costs build time. Try it; keep it if the job stays well
  inside its time.
- The test build with the scripted finger is `cmake -B build -DPTDL_FINGER=/finger.c`
  (`tools/check/touch/Dockerfile`); `tools/test_touch.py` runs an image named in its `IMAGE`, and
  can put a command in front of the app (`VALGRIND`).
- Two renders of one layout must be byte-identical in `tools/check.py`; that uses libfaketime in
  the check image. The sanitizer run does not need to compare pictures; it needs the app to run
  through every layout and case and end with exit code 0.
- ASan and valgrind overlap. Valgrind stays as it is for now; whether it can go is a question for
  after this has run for a while.

## Scope

1. An image for the sanitizer build (for example `tools/check/sanitize/Dockerfile`): the app with
   the scripted finger, built with `-fsanitize=address,undefined`, also
   `-fsanitize=float-cast-overflow`, with `-fno-sanitize-recover=all` and `-fno-omit-frame-pointer`,
   and with symbols. Leak detection on.
2. A mode of `tools/check.py` (for example `python3 tools/check.py sanitize`) that builds this image
   and runs with it: every layout and render case that `step_render` runs, and every case of the
   scripted finger. A report of a sanitizer fails the step and is printed with its stack. The plain
   `python3 tools/check.py` stays as fast as it is and does not run this mode.
3. A second job in `.github/workflows/check.yaml` that runs this mode, beside the existing job and
   not after it, with a time limit.
4. What the run finds: a report in the app's own code is not fixed here and not suppressed: stop
   and report it with its stack, the planner writes the ticket. A report inside LVGL, cJSON or
   libcurl that is not caused by the app gets a line in a suppression file with the reason.
5. `docs/development/building.md`: the new mode, when to run it (before review of a ticket that
   changes C code), how to read a report. `docs/development/reviewer.md` if it lists what a review
   runs. `docs/development/architecture.md` if it lists the files of `tools/`.
6. No version and no changelog line: a user of the app notices nothing.

## Acceptance criteria

- [x] `python3 tools/check.py sanitize` runs all layouts, render cases and touch cases with the sanitizer build and ends with PASS, or the ticket is stopped with the reports it found
- [x] A fault put into a scratch copy of the app on purpose (a write past a buffer, a use of a freed label, a cast of NaN to int) each fails the mode with a report that names file and line; none of these is in the commit
- [x] The time of the mode on this machine is written down; the job on GitHub has a limit that fits it
- [x] The plain `python3 tools/check.py` passes and takes no longer than before
- [x] Nothing under `pi_touch_display_light/` is changed

## Verification

Built: `tools/check/sanitize/Dockerfile` (`debian:trixie-slim`, gcc 14, LVGL instrumented too, libfaketime
so that the renders see the clock of `step_render`), the mode `sanitize` of `tools/check.py`, `--image` of
`tools/test_touch.py`, the job `sanitize` in `check.yaml`, the documents. No suppression file: nothing was
reported, in our code or in a library.

- `python3 tools/check.py sanitize`, from the working tree, exit code 0:
  `PASS  sanitizer build`, `PASS  render, sanitized (17 pictures)`,
  `PASS  touch, sanitized (70 of 70 cases passed in 68 s)`. No sanitizer report.
- Instrumented: `nm` finds `__asan_report*` and `__ubsan_handle_*` references in `liblvgl.a` (917 and 665)
  and `__ubsan_handle_float_cast_overflow_abort` among those of the executable.
- Faults, one per scratch copy, none in the commit; each ends the mode with exit code 1:
  - write past a buffer (`ui_value.c`): `AddressSanitizer: heap-buffer-overflow /src/src/ui_value.c:25 in value_update`
  - use of a freed label (`ui_value.c`): `heap-use-after-free` in `lv_label.c:1452`, with
    `value_update /src/src/ui_value.c:25` in the stacks of the use, the free and the allocation
  - NaN cast to int (`ui_bar.c`): `/src/src/ui_bar.c:50:5: runtime error: nan is outside the range of representable values of type 'int'`
    (the renders fail; the touch cases pass, as no touch panel has a bar widget)
  - a leak (`ui_value.c`, to see that leak detection works in the container): `LeakSanitizer: detected memory leaks`,
    `value_update /src/src/ui_value.c:25`
- Times on this machine (12 cores, WSL): the whole mode 85 s with cached images; without cache the app's
  build stage 107 s and the sanitizer image 146 s; its compile alone on 4 cores 57 s; the touch cases 68 to
  77 s with 8 at a time, 130 s with 4 at a time. The job has a limit of 20 minutes, as the other one.
- `python3 tools/check.py`: all steps PASS, 127 s and 114 s in two runs; the script of HEAD on an export of
  HEAD, run between them, 182 s. The plain run does not build or run the new mode.
- `git diff main --stat` names nothing under `pi_touch_display_light/`.

Not verified: the job on GitHub, seen only after a push. To look at: under "Check app" the job `sanitize`
beside `check`, its result and its duration. The mock test and the editor API (`web.c`) are not run by the
mode, and `places.c` only with demo data, as the ticket's scope says renders and touch cases. The wrap of
the clock and faults of logic are not found by this.

## Functional test

- [x] After the push: the job of the sanitizer build appears under "Check app" on GitHub and ends green; its time is noted here

## Log

- 2027-01-01 planner-fable: draft written from the maintainer's idea.
- 2027-01-01 planner-fable: the maintainer decided that all three kinds are set up.
- 2027-01-01 planner-fable: planned and split: this ticket is the sanitizer build; static analysis is
  T-0096, fuzzing T-0097.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0092
- 2027-01-01 ticket-builder: in_progress -> review. sanitizer build and mode check.py sanitize; no report found
- 2027-01-01 wolkstein: finished ticket/T-0092 at b075cf51289803872dfaa78d31cb6231060add05
- 2027-01-01 planner-fable: reviewed. Read the change to `tools/check.py`, `tools/test_touch.py`, the
  new Dockerfile and the workflow. In the working tree `python3 tools/check.py sanitize` passed
  (build, 17 pictures, touch 70 of 70; 84 s with the images there) and the plain `python3
  tools/check.py` passed in all nine steps. The builder's four faults put in on purpose were not
  repeated by the planner. Accepted. Noted for later: the mode does not run the mock test or the
  editor's server, so `web.c` is not exercised with the sanitizers (T-0091).
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 1. seen by the maintainer on GitHub after the push of 0f50854: the job sanitize ended green; 273 s, beside the job check with 227 s (times read by the planner from the public API)
- 2027-01-01 wolkstein: functional test pending -> confirmed

## Result

A second test image on Debian with gcc builds the app and LVGL with AddressSanitizer, leak
detection and UndefinedBehaviorSanitizer; `python3 tools/check.py sanitize` runs every render and
every touch case with it, and a second job of the check workflow runs that mode. The first run
found nothing in the app. Faults put into scratch copies on purpose (a write past a buffer, a
freed label, NaN to int, a leak) were each reported with file and line. Nothing under
`pi_touch_display_light/` changed. Not seen yet: the job on GitHub.
