---
id: T-0097
title: Fuzzing on GitHub: the parsers that read input from outside
type: feature
state: done
tier: complex
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0096]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/decisions.md, docs/development/building.md, pi_touch_display_light/src/ws.c, pi_touch_display_light/src/web.c, pi_touch_display_light/src/config.c, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/CMakeLists.txt, .github/workflows/check.yaml]
commits: [58dc41a]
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

- [x] Each target that could be reached runs for 60 s here without a finding, or its finding is listed with its input and stack and the target is left out of the run on GitHub with a note
- [x] A target of a parser that is known to be sound is shown to work: a fault put into a scratch copy on purpose is found by the fuzzer within its time; not in the commit
- [x] `python3 tools/check.py fuzz` and the plain `python3 tools/check.py` pass; the time of the fuzz mode is written down
- [x] Nothing under `pi_touch_display_light/` is changed
- [x] No seed holds data of a real installation

## Verification

All five parsers are reached without a change to the app; what an input is stands in building.md.

### Findings

None is fixed here. "From Home Assistant" means the WebSocket messages, a trusted peer that does not send
this today; "undefined" that the sanitizer reports undefined behaviour, whose effect in the release build is not a crash
as far as the code shows (not measured). Line numbers are as of 0.7.7 before T-0099 (F8 is now in `places.c:110`). F1, F2, F5, F6 and F8 were found by the
fuzzer with the app as it is or with the findings before them fixed in a scratch copy; the others are the lines beside
them, each shown with an input written by hand and given to the target.

| | Where | Input | Report | Reached in the running app |
|---|---|---|---|---|
| F1 | `ha.c:55`, `ptdl_entity_get` from `apply_entities` (283 and 293) | `{"id":2,"type":"event","event":{"c":["x"]}}`, the same with `"a"` | `null pointer passed as argument 2` of `strcmp` | Yes, from Home Assistant. **Crash**: a mock that sends `{"a":["x"]}` ends the release build with `FATAL: signal SIGSEGV at address 0x0`, exit code 139. Known from T-0091 |
| F2 | `ha.c:202`, `apply_energy_stats` | answer 7 with `{"sensor.mock_solar":[{"start":1e30,"change":1}]}` (after answers 1 and 6, see below) | `1e+27 is outside the range of representable values of type 'long'` | Yes, from Home Assistant, with an energy widget. Undefined |
| F3 | `ha.c:236`, `parse_time` | `{"id":3,"type":"event","event":{"forecast":[{"datetime":"-2147483648-06-15T13:00:00"}]}}` | `signed integer overflow: -2147483648 - 1900` | Yes, from Home Assistant, forecast or statistics. Undefined |
| F4 | `ha.c:237`, `parse_time` | the same with `"2026-2147483648-15T13:00:00"` | `signed integer overflow: -2147483648 - 1` | as F3 |
| F5 | `ha.c:240`, `parse_time` | the same with `"2026-06-15T13:00:00+999999999:00"` | `signed integer overflow: 999999999 * 3600` | as F3 |
| F6 | `config.c:295`, `ptdl_trip_load` | `{"sensor.mock_total\|Trip":{"elapsed":1e30}}` as `trips.json` | `1e+30 is outside the range of representable values of type 'long'` | Only by a damaged or edited `/data/trips.json`; the app writes this file itself |
| F7 | `config.c:294` and `296`, `ptdl_trip_load` | the same with `"since"` and `"from"` | the same | as F6 |
| F8 | `places.c:105`, `ptdl_geo_dir` | `0{"elements":[{"lat":1e999,"lon":8.7,"tags":{"shop":"bakery"}}]}` | `-nan is outside the range of representable values of type 'int'` | Yes, from a map server (also an own `places_server`): a place at infinity has the distance NaN, which passes `dist_km > radius_km`, and `ui_places.c` calls `ptdl_geo_dir` for each row. Undefined; the distance shown would be `nan km` |

F2 needs these two lines before it: `{"id":1,"type":"result","success":true,"result":{"time_zone":"UTC"}}` and
`{"id":6,"type":"result","success":true,"result":{"energy_sources":[{"type":"solar","stat_energy_from":"sensor.mock_solar"}]}}`.

Seen while reading, not by a sanitizer: `local_midnight` in `ha.c` does not look at the result of `localtime_r`; for a
`start` such as 1e21 that fits F2's cast but is no date, it returns NULL and `mktime` gets a struct that was never
filled.

### Runs

- `python3 tools/check.py fuzz`, exit code 0, 64 s with the images in the cache: `PASS fuzz build`, `SKIP` for `config`,
  `ha` and `places` with the reason, `PASS  fuzz web (1216687 inputs in 60 s)`, `PASS  fuzz ws (964933 inputs in 60 s)`.
  Without cache the image took 52 s more, and the app's build stage takes 107 s (T-0092).
- With the app as it is, `ha` and `places` fail within their 60 s (F1, F8); `config` failed in one run (F6) and passed in
  others.
- With F1 to F8 fixed in a scratch copy of the app, to look behind them: `ha`, `config` and `places` ten minutes each (2.0
  to 3.5 million inputs) and `ws` with them (7.4 million): nothing more. `web` ten minutes (8.7 million): nothing.
  Largest memory of a target 733 MB.
- Coverage (`llvm-cov`, scratch build): every line of the parsers is reached in all five files; not reached are the
  connection, the demo data, failures of `malloc` or of a thread, and in `web.c` the listening socket with its check of the peer.
- Faults put in on purpose in a scratch copy, none in the commit, each found within 60 s: no room for the final 0
  of a message in `ws.c` (`heap-buffer-overflow ... ws.c:166 in ptdl_ws_poll`, 1 s), a very large `Content-Length` let through in
  `web.c` (`the body is longer than what was received`), a leak in `ptdl_config_panel_save` (`LeakSanitizer`; the
  replay names `config.c:244`). An endless loop in `fill_info` of `places.c` was not met in 60 s (it needs one tag with
  one value); given by hand it is reported as `libFuzzer: timeout after 11 seconds` with the stack.
- `git diff main --stat` names nothing under `pi_touch_display_light/`. Every seed was written for this ticket, with
  the mock's names, `.example` addresses and places around 49.41, 8.69.

After the merge of main with T-0099 (the numbers above are from before it):

- `places` follows the changed functions: after the first search a smaller radius is tapped as `places_check` of
  `ui_places.c` does it, so a list that is complete far enough is kept (`ptdl_places_use`) and otherwise a request waits
  its half second; an answer with `~` has another radius tapped while it arrives, and the request is broken off through the
  progress callback. New seeds: `more-than-fit`, `more-than-fit-near`, `server-limit`, `broken-off`.
- Coverage of `places.c`: 413 of 475 lines; every line of the parsers, of `full_km`, `ptdl_places_use`, the wait and the
  breaking off. Not reached: the demo, a widget that is not shown, no memory, no thread, an article overtaken by another.
  Not checked by a rule of the target: that `full_km` names the right distance, only that it is within the radius.
- F8 is still there: the input gives `src/places.c:110:12: runtime error: -nan is outside the range of representable values of type 'int'`.
- `python3 tools/check.py fuzz`, exit code 0: `web` 1231557 and `ws` 909143 inputs in 60 s, the other three `SKIP`.
- `places` with F8 fixed in a scratch copy, ten minutes: 4041634 inputs, nothing found.
- `python3 tools/check.py` exit code 0 (touch 71 of 71, `WARN` for the 659 lines of `places.c`); `python3 tools/check.py
  sanitize` exit code 0 (17 pictures, touch 71 of 71).

Not verified: the workflow on GitHub, that the artifact is uploaded after a failure, and the weekly run. Memory that is
read before it is written is not seen by these sanitizers. Debian's cJSON is 1.7.18 and its C library glibc; the app
has 1.7.19 and musl.

## Functional test

- [x] After the push: the fuzz job ends green on GitHub within its time limit
- [x] After the push: the run is called Fuzzing; its log shows config, ha and places as SKIP, ws and web as PASS
- [ ] After the first weekly run: it ended green, or its kept input is handed to the planner

## Log

- 2027-01-01 planner-fable: written as the third part of the maintainer's decision of 2027-01-01 (see T-0092).
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0097
- 2027-01-01 ticket-builder-complex: decision: a target includes the source file it tests and replaces recv, send, fopen, pthread_create, time and the curl functions by stand-ins, instead of a socketpair or temporary files: nothing waits, an input always does the same, 5000 to 25000 inputs a second. The app is not changed.
- 2027-01-01 ticket-builder-complex: decision: places is driven through the public functions of places.c only, with libcurl replaced, so that after the split of T-0101 it needs one more #include (a name that is static in both files would need two objects instead).
- 2027-01-01 ticket-builder-complex: decision: cJSON stays the library of Debian. Compiled with instrumentation (1.7.19, scratch image) the targets reached the same lines of our code in 60 s (ha 66.5 % of the lines with both, config and places within 0.4), so a further download is not worth it.
- 2027-01-01 ticket-builder-complex: decision: the running and printing is a script of its own, tools/fuzz.py, as tools/test_touch.py is; check.py would have passed its limit of 600 lines.
- 2027-01-01 ticket-builder-complex: decision: targets left out are listed in tools/check/fuzz/left_out.json, so that the command without a target behaves the same here and on GitHub; the workflow names them in its comment. config is left out although many runs of 60 s pass: whether its finding shows is chance.
- 2027-01-01 ticket-builder-complex: a fault put in on purpose was first not found by the target ws: the stand-in for the socket closed the connection in the same poll as the last piece, which the app drops. Corrected (peer.h), then found in 1 s; seeds length-of-the-buffer and long-ping added.
- 2027-01-01 ticket-builder-complex: in_progress -> review. fuzz mode, five targets, workflow; eight findings in ha.c, config.c and places.c listed, their targets left out of the run
- 2027-01-01 ticket-builder-complex: functional test pending -> pending
- 2027-01-01 ticket-builder-complex: main merged (T-0098, T-0099); the target places follows the changed functions and reaches the new code, F8 is still there; all checks run again, see Verification
- 2027-01-01 wolkstein: finished ticket/T-0097 at 1bef6e63195b22bb61f96fdd2ea2d834f5fb4f99
- 2027-01-01 planner-fable: reviewed. Read the workflow, the change to `tools/check.py` and the list of
  targets left out; the harness sources were not read line by line. After the builder had brought
  the branch up to `main` (T-0099 changed what the `places` target uses), in the working tree:
  `python3 tools/check.py fuzz` exit 0 (`web` 1,327,921 and `ws` 973,933 inputs in 60 s; `config`, `ha`
  and `places` skipped as listed) and `python3 tools/check.py` exit 0 (touch 71 of 71, `WARN rules`
  for `places.c`). Not repeated by the planner: the faults put in on purpose, the replays of F1
  to F8, the crash of F1 against a mock, the ten-minute runs. The findings go to T-0102. Accepted
  with three of five targets left out, which T-0102 ends.
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 planner-fable: functional test, ticked item(s) 1. read by the planner from the public API after the maintainer's push of a257102: workflow Fuzzing success, job fuzz 202 s of its 45 min
- 2027-01-01 maintainer: functional test, ticked item(s) 2. Overtaken by T-0102: the log shows all five targets as PASS, none as SKIP

## Result

Five libFuzzer targets under `tools/check/fuzz/` (WebSocket frames, Home Assistant messages, the
configuration and trip files, the editor's HTTP server, the map and Wikipedia answers), each
including its source file with stand-ins for sockets, files, threads, the clock and libcurl;
`python3 tools/check.py fuzz` and the workflow `fuzz.yaml`. The first runs found eight faults in
the app (F1 to F8 in the Verification, one of them a crash on a message from Home Assistant);
they are not fixed here but in T-0102, and until then `config`, `ha` and `places` are left out on
GitHub. Nothing under `pi_touch_display_light/` changed. Not seen yet: the run on GitHub.
