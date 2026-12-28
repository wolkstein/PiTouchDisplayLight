---
id: T-0027
title: Limits for program size and memory use
type: chore
state: in_progress
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: [T-0026]
context: [docs/PROJECT.md, docs/development/building.md, pi_touch_display_light/src/main.c, tools/check.py]
commits: []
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

- [ ] The check fails when a limit is exceeded (shown by lowering a limit temporarily)
- [ ] The limits and the values they were derived from are in the repository
- [ ] The documents say who may raise a limit and how

## Verification

Run `python3 tools/check.py`; lower each limit once to see the step fail, and restore it. You were given a working tree: work and commit only there.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 planner-fable: ready -> in_progress. Branch ticket/T-0027

## Result

