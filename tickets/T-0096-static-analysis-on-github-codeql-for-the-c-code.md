---
id: T-0096
title: Static analysis on GitHub: CodeQL for the C code, the editor's script and the tools
type: feature
state: in_progress
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0092]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/decisions.md, docs/development/building.md, .github/workflows/check.yaml, pi_touch_display_light/Dockerfile, pi_touch_display_light/CMakeLists.txt]
commits: []
functional_test: pending
---

## Goal

GitHub's CodeQL reads the code with every push and on a schedule: the C code of the app, the
script of the editor, and the Python of `tools/`. What it finds appears under Security, Code
scanning, of the repository.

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
- CodeQL is free for a public repository and runs as a workflow of its own with the action
  `github/codeql-action`. Read its current documentation before writing the workflow (which major
  version is current, how languages and a manual build are given, which permissions it needs);
  do not write it from memory.
- For C, CodeQL has to watch a build. The release build runs in an Alpine container, which CodeQL
  does not follow. So the workflow builds the app directly on the `ubuntu-24.04` runner: the
  packages for libdrm, cJSON and libcurl from apt, LVGL fetched by the `CMakeLists.txt` itself
  (`FetchContent`, when `PTDL_LVGL_DIR` is not given). That the app builds on Ubuntu this way is
  not known yet; show it in a container of `ubuntu:24.04` before writing the workflow.
- LVGL is not ours: its findings are not wanted. Limit the results to the app's own files (a
  CodeQL configuration with paths, or a filter the documentation names).
- The other workflows give `permissions: contents: read`; this one needs in addition what the
  action's documentation says for writing results, and nothing more.
- Neither the builder nor the planner can see the Security tab or create anything on GitHub. What
  the analysis says is first seen by the maintainer after the push.
- A second analyzer was thought of (`gcc -fanalyzer`, cppcheck). Try `gcc -fanalyzer` once by hand
  on the app's own files and say what it reports; it goes into the check only if it finds
  something real and does not drown it in noise. That decision is the planner's, from your report.

## Scope

1. `.github/workflows/codeql.yaml`: on push to `main`, on pull requests, and once a week; languages
   C, JavaScript (the editor) and Python (the tools); the C build as described; results limited to
   the app's own code; actions given by their major version as in the other workflows; a time
   limit.
2. The try of `gcc -fanalyzer`, reported in the Verification; no change to the check from it
   unless the planner says so.
3. `docs/development/building.md` or `workflow.md`, where the checks on GitHub are described: what
   CodeQL is, where its results are, and that a finding becomes a ticket like any other fault.
   `CONTRIBUTING.md` if it lists the checks a pull request meets.
4. No version and no changelog line.

## Acceptance criteria

- [ ] The build commands of the workflow build the app in a fresh container of `ubuntu:24.04`, shown with the output
- [ ] The workflow file is valid YAML and passes `python3 tools/check.py` (its YAML step)
- [ ] The Verification says what `gcc -fanalyzer` reported on the app's own files
- [ ] Nothing under `pi_touch_display_light/` is changed

## Verification

The container build and the analyzer try with their output. The workflow itself runs only on
GitHub: say what the maintainer has to look at after the push.

## Functional test

- [ ] After the push: the workflow "CodeQL" ends green on GitHub
- [ ] Under Security, Code scanning, the results are there; what it lists is told to the planner, who makes tickets from it

## Log

- 2027-01-01 planner-fable: written as the second part of the maintainer's decision of 2027-01-01 (see T-0092).
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0096

## Result
