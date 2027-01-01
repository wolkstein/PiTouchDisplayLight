---
id: T-0092
title: The app is checked with a sanitizer build on GitHub (memory faults, undefined behaviour)
type: feature
state: in_progress
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/decisions.md, docs/development/building.md, tools/check.py, tools/test_touch.py, tools/check/touch/Dockerfile, pi_touch_display_light/Dockerfile, pi_touch_display_light/CMakeLists.txt, .github/workflows/check.yaml]
commits: []
functional_test: pending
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

- [ ] `python3 tools/check.py sanitize` runs all layouts, render cases and touch cases with the sanitizer build and ends with PASS, or the ticket is stopped with the reports it found
- [ ] A fault put into a scratch copy of the app on purpose (a write past a buffer, a use of a freed label, a cast of NaN to int) each fails the mode with a report that names file and line; none of these is in the commit
- [ ] The time of the mode on this machine is written down; the job on GitHub has a limit that fits it
- [ ] The plain `python3 tools/check.py` passes and takes no longer than before
- [ ] Nothing under `pi_touch_display_light/` is changed

## Verification

The runs above with their output. The job on GitHub can be seen only after the maintainer's push:
say so, and what to look at.

## Functional test

- [ ] After the push: the job of the sanitizer build appears under "Check app" on GitHub and ends green; its time is noted here

## Log

- 2027-01-01 planner-fable: draft written from the maintainer's idea.
- 2027-01-01 planner-fable: the maintainer decided that all three kinds are set up.
- 2027-01-01 planner-fable: planned and split: this ticket is the sanitizer build; static analysis is
  T-0096, fuzzing T-0097.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0092

## Result
