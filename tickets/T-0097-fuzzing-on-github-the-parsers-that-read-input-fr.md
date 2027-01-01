---
id: T-0097
title: Fuzzing on GitHub: the parsers that read input from outside
type: feature
state: in_progress
tier: complex
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0096]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/decisions.md, docs/development/building.md, pi_touch_display_light/src/ws.c, pi_touch_display_light/src/web.c, pi_touch_display_light/src/config.c, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/CMakeLists.txt, .github/workflows/check.yaml]
commits: []
functional_test: pending
---

## Goal

The parts of the app that read input from outside are fed with random and mutated input by a
fuzzer, under the sanitizers, for a short time with every push and for longer once a week. A
crash, a hang or a sanitizer report fails the run and leaves the input that caused it.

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
- What reads input from outside, and from whom:
  - `ws.c`: the WebSocket frames of Home Assistant (lengths, masks, fragments).
  - `ha.c`: the JSON messages inside them (`on_message` and what it calls; `apply_entities` is
    known to crash on an array where an object is expected, T-0091).
  - `config.c`: the layout, from the app options and from `/data/panel.json`, and `trips.json`.
  - `web.c`: the HTTP request of the editor (request line, headers, `Content-Length`, body).
  - `places.c`: the answers of the map server and of Wikipedia (`parse_places` and the Wikipedia
    parser). Read it for those functions; it is not in `context:` for its size.
- Most of these functions are `static` and read from a socket or a file. The app must not be
  rebuilt for the fuzzer: nothing under `pi_touch_display_light/` changes. A harness can reach a
  static function by including the `.c` file into its own translation unit, and can feed a socket
  function through a `socketpair` or a file through a temporary file; what the included file needs
  from the rest of the app (`ptdl_log`, `ptdl_info`, functions of the UI) is stubbed in the
  harness. If one of the five cannot be reached without changing the app, say which and why, and
  leave it out; do not change the app.
- The engine is libFuzzer (clang, `-fsanitize=fuzzer,address,undefined`), in an image of its own
  on Debian or Ubuntu like the sanitizer build of T-0092, which is built first; use what it set up
  where it fits.
- A fuzzer finds things. What it finds in the app is not fixed here: keep the input, stop at the
  end with a list (target, input, stack), the planner writes the tickets. A target with a known
  crash cannot run green: such a target is built and kept but left out of the run on GitHub, named
  in the workflow with its ticket, until the fault is fixed.
- Time: the check on GitHub should stay in minutes. Per push each target runs for a short fixed
  time (start with 60 s); the weekly run gives each target longer (start with 10 minutes).
- Seeds: a small corpus per target in the repository, written by hand from the protocol (a valid
  frame, a valid entities event, the layouts of `tools/check/layouts`, a valid request). No data of
  a real installation: no entity names, places or positions other than the neutral test position
  and the mock's names.

## Scope

1. `tools/check/fuzz/`: one harness per target, the stubs, the seed corpora, a Dockerfile.
2. A mode `python3 tools/check.py fuzz [SECONDS] [TARGET ...]` that builds the image and runs the
   targets, each for the given time, and fails on a crash, a hang or a report, printing where the
   input was kept. Not part of the plain `python3 tools/check.py`.
3. A job on GitHub for pushes (short) and a weekly one (long); an input that fails is kept as an
   artifact of the run.
4. `docs/development/building.md`: the mode, how to add a target, how to replay a kept input, what
   to do with a finding. `architecture.md` where it lists `tools/`.
5. No version and no changelog line.

## Acceptance criteria

- [ ] Each target that could be reached runs for 60 s here without a finding, or its finding is listed with its input and stack and the target is left out of the run on GitHub with a note
- [ ] A target of a parser that is known to be sound is shown to work: a fault put into a scratch copy on purpose is found by the fuzzer within its time; not in the commit
- [ ] `python3 tools/check.py fuzz` and the plain `python3 tools/check.py` pass; the time of the fuzz mode is written down
- [ ] Nothing under `pi_touch_display_light/` is changed
- [ ] No seed holds data of a real installation

## Verification

The runs with their output, the list of findings, and which targets could not be reached and why.
The jobs on GitHub are seen only after the push.

## Functional test

- [ ] After the push: the fuzz job ends green on GitHub within its time limit
- [ ] After the first weekly run: it ended green, or its kept input is handed to the planner

## Log

- 2027-01-01 planner-fable: written as the third part of the maintainer's decision of 2027-01-01 (see T-0092).
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0097

## Result
