---
id: T-0026
title: One command that checks the app
type: chore
state: done
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: [T-0017]
context: [docs/development/building.md, docs/development/architecture.md, pi_touch_display_light/src/main.c, pi_touch_display_light/Dockerfile, .github/workflows/image.yaml, .github/workflows/tickets.yaml]
commits: [ec01e72]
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

- [x] `python3 tools/check.py` passes on the current tree and exits non-zero when a step fails
- [x] Two consecutive `tools/check.py render` runs produce identical files
- [x] The layouts cover every widget type
- [x] The workflow file parses and names the paths that trigger it
- [x] building.md describes the command

## Verification

Run the command; break something on purpose (a syntax error in a layout, a failing YAML file) to see it fail, and undo it. The GitHub workflow cannot be run locally: say so.

Run on amd64 (WSL2, Docker 29.10.2) by ticket-builder:

- `python3 tools/check.py`: six PASS lines (build, render with 5 pictures, mock test, YAML files, editor script, tickets), exit 0.
- Broken on purpose in a copy of the tree, each gave FAIL and exit 1: JSON syntax error in a layout, unknown widget type in a layout, YAML syntax error in `repository.yaml`, JavaScript syntax error in the editor, C syntax error (build FAIL, render and mock test "not run"), a blank picture (threshold lowered for this), faking of the clock switched off, a mock test that fails, an invalid ticket state.
- `check.py render` twice, 75 s apart, and six more runs with 36 busy loops on 12 CPUs: byte-identical.
- Looked at all five pictures: all nine widget types and both footers are fully visible.
- `--quick` with no app image builds it.
- `.github/workflows/check.yaml` parses (PyYAML, actionlint) and names its trigger paths.

Not verified: the workflow has not run on GitHub (it cannot be run locally), and nothing was tried on an arm64 host. Nothing to try on the device: the app is unchanged.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 ticket-builder: ready -> in_progress
- 2026-12-28 ticket-builder: in_progress -> review. tools/check.py with render mode, layouts, faketime test image, workflow and building.md; checks pass, workflow not yet run on GitHub
- 2026-12-28 planner-fable: review -> done. Review passed

## Result

`tools/check.py` is the standard check. Reviewed by the planner: full run with six PASS, two renders compared by checksum (identical), workflow and layouts read (invented entities only). The GitHub workflow runs with the next push. What the pictures do not cover yet, compiler warnings, and naming the command in the builder and reviewer rules are T-0031.
