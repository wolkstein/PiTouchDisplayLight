---
id: T-0027
title: Limits for program size and memory use
type: chore
state: done
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: [T-0026]
context: [docs/PROJECT.md, docs/development/building.md, pi_touch_display_light/src/main.c, tools/check.py]
commits: [3faf28c]
functional_test: confirmed
---

## Goal

The first rule of the project is simplicity and low memory use. Make it a limit that a check enforces, so that no change makes the panel heavier without someone deciding it.

## Context

On the device the panel uses about 9 to 10 MB RSS (the heartbeat line `Alive: uptime ..., RSS ...` in `main.c` reads it from `/proc/self/statm` or status). The local test image is built for the host architecture, so absolute numbers differ from the arm64 release; the check guards against growth, it does not measure the device. `tools/check.py` from T-0026 already builds and renders.

## Scope

- The app prints one line with its peak memory (VmHWM) at the end of a `--snapshot` run; nothing else changes in the app, and nothing a user sees, so no version bump and no changelog line.
- `tools/check.py` gets a step that measures the size of the stripped executable, the size of the image, and the peak memory of the render of the largest check layout, and compares them with limits in `tools/check/budgets.json`.
- Set the limits to the measured values plus about 15 percent, rounded. Write the measured values and the date next to them.
- PROJECT.md and workflow.md say: raising a limit is a decision of the planner, with the reason in the ticket.

Not in scope: measuring on the device, reducing memory use.

## Acceptance criteria

- [x] The check fails when a limit is exceeded (shown by lowering a limit temporarily)
- [x] The limits and the values they were derived from are in the repository
- [x] The documents say who may raise a limit and how

## Verification

Run `python3 tools/check.py`; lower each limit once to see the step fail, and restore it. You were given a working tree: work and commit only there.

Run on 2026-12-28 in the working tree (amd64, Docker with the containerd image store):

- `python3 tools/check.py`: all seven steps PASS; `budgets (executable 879 of 1010 KiB, image
  19165 of 22000 KiB, peak memory 13696 of 16000 KiB)`.
- Each limit lowered to 100 in turn, `python3 tools/check.py --quick`: the budgets step FAILed
  naming that value (879, 19165, 13824 KiB), exit code 1, all other steps PASS; file restored.
- Peak memory over repeated renders of the five pictures: 13312 to 13952 kB. The limit is derived
  from the highest.
- Build of the build stage without cache: no compiler warning outside `/lvgl/`.

How two points of the scope were read:

- "Largest check layout": the step takes the highest peak over all pictures of all layouts, so
  the largest cannot be missed and need not be named.
- "Size of the image": the sum of all files in an export of a container. `docker image inspect
  .Size` was not used because it depends on the image store of the host.

Not verified: the step on the GitHub runner or another Docker image store; anything on arm64 or
the device. The heartbeat's RSS reading shares the changed function and runs only with a real
display (see Functional test).

## Functional test

- [x] The heartbeat line `Alive: uptime ..., RSS ... MB` still shows a plausible value (about 9 to 10 MB)

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 planner-fable: ready -> in_progress. Branch ticket/T-0027
- 2026-12-28 ticket-builder: functional test none -> pending
- 2026-12-28 ticket-builder: in_progress -> review. budgets step in tools/check.py with limits in tools/check/budgets.json; app prints its peak memory after a snapshot
- 2026-12-28 planner-fable: finished ticket/T-0027 at bd5443ec71b5bcbce67c98bef11b089bde2b3cfe
- 2026-12-28 planner-fable: review -> done. Review passed
- 2026-12-28 maintainer: functional test pending -> confirmed. Seen on the device with 0.5.3 on 28 December 2026: Alive: uptime 5 s, RSS 11.2 MB

## Result

The first rule of the project is now a limit: executable 879 of 1010 KiB, image 19165 of 22000 KiB, peak memory 13952 of 16000 KiB on the amd64 test image. Reviewed by the planner from the branch diff; the full check was run on the staged squash with seven PASS. Accepted readings: the peak is the highest over all pictures; the image size is the sum of its files, independent of the host's image store. For comparison, the device showed 9.4 to 17.7 MB RSS in a night run on 28 December 2026 (see T-0015).
