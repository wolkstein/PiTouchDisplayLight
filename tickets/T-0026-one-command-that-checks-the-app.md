---
id: T-0026
title: One command that checks the app
type: chore
state: ready
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: [T-0017]
context: [docs/development/building.md, docs/development/architecture.md, pi_touch_display_light/src/main.c, pi_touch_display_light/Dockerfile, .github/workflows/image.yaml, .github/workflows/tickets.yaml]
commits: []
---

## Goal

Verification is described in prose and repeated by hand. Builders, reviewers and CI need one command that builds the app and checks what can be checked without the device, with a clear pass or fail.

## Context

building.md describes the manual steps: the Docker build, rendering the panel into a PNG with `--snapshot ... --demo`, parsing the YAML files, checking the editor's JavaScript, `tools/tickets.py check`. T-0017 adds a mock Home Assistant server and a script that runs the app against it. Rendered pictures contain the clock and dates, so two renders differ unless time is fixed; for a refactoring we need to prove that pictures are identical before and after.

## Scope

- `tools/check.py` (Python standard library, Docker as the only other requirement) with the steps: build the image; render a fixed set of layouts kept in `tools/check/layouts/*.json` (cover every widget type and the footer) and fail if the app exits with an error, the picture is missing, has the wrong size or is blank; run the mock test of T-0017; parse the YAML files; check the editor's JavaScript; run `tools/tickets.py check`. One line per step, non-zero exit on any failure. `--quick` skips the Docker build if the image exists.
- A mode `tools/check.py render DIR` that writes the pictures of all layouts with time fixed to a constant, so that two runs give byte-identical files. Find the simplest reliable way to fix the time for a test (for example `libfaketime` installed only in the test container); the app itself must not get heavier for it. If no way works without changing the app's code noticeably, stop and report.
- A GitHub Actions workflow that runs `tools/check.py` on pushes and pull requests that touch the app or the tools (amd64 runner; this is a test build, not the release image).
- building.md describes the command and replaces the manual steps it covers.

Not in scope: comparing against stored reference pictures; memory and size limits (T-0027).

## Acceptance criteria

- [ ] `python3 tools/check.py` passes on the current tree and exits non-zero when a step fails
- [ ] Two consecutive `tools/check.py render` runs produce identical files
- [ ] The layouts cover every widget type
- [ ] The workflow file parses and names the paths that trigger it
- [ ] building.md describes the command

## Verification

Run the command; break something on purpose (a syntax error in a layout, a failing YAML file) to see it fail, and undo it. The GitHub workflow cannot be run locally: say so.

## Log

- 2026-12-28 planner-fable: draft -> ready

## Result

