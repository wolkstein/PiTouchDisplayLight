---
id: T-0096
title: Static analysis on GitHub: CodeQL for the C code, the editor's script and the tools
type: feature
state: done
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0092]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/decisions.md, docs/development/building.md, .github/workflows/check.yaml, pi_touch_display_light/Dockerfile, pi_touch_display_light/CMakeLists.txt]
commits: [964194e]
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

- [x] The build commands of the workflow build the app in a fresh container of `ubuntu:24.04`, shown with the output
- [x] The workflow file is valid YAML and passes `python3 tools/check.py` (its YAML step)
- [x] The Verification says what `gcc -fanalyzer` reported on the app's own files
- [x] Nothing under `pi_touch_display_light/` is changed

## Verification

**Documentation the workflow rests on** (read 2027-01-01):
- `github/codeql-action`, README on `main` and `init/action.yml`: v4 is the latest major version (v3 still supported), runs on
  node24; `security-events: write`, `contents: read` in addition only for private repositories (kept for the checkout,
  as the other workflows have it); build modes `none`, `autobuild`, `manual`; with `manual` the build steps stand between
  `init` and `analyze`. Latest bundle then: CodeQL 2.27.7.
- docs.github.com, "Workflow configuration options for code scanning": `paths` and `paths-ignore` do not work for C that is
  built; "For analysis where code is built, if you want to limit code scanning to specific directories in your project, you
  must specify appropriate build steps in the workflow." Hence LVGL is built before `init`, and no configuration file.
- docs.github.com, "CodeQL code scanning for compiled languages" and "CodeQL build options and steps for compiled
  languages" (identifiers, manual build); codeql.github.com, "Supported languages and frameworks" (`.html` is read for
  JavaScript).
- `actions/checkout@v4` as in the other workflows (the latest release is v7.0.1; not changed here).

**Build on Ubuntu**, in a fresh `ubuntu:24.04` container with the repository mounted read-only (gcc 13.3.0, cmake 3.28.3).
The container first got `build-essential cmake git ca-certificates pkg-config`, which the runner has already, then the
workflow's commands:

```
== lvgl step: ok, app objects built by it: 0
[100%] Linking C executable pi-touch-display-light
[100%] Built target pi-touch-display-light
-rwxr-xr-x 1 root root 1098552 /tmp/runner/build/pi-touch-display-light
== second step: app objects 19, other objects 0, warnings 28
```

So the step that CodeQL watches compiles the 19 files of the app and nothing of LVGL. The warnings are LVGL's `#warning`
lines from its headers, and two `-Wformat-truncation` warnings in our files that the Alpine build does not give (below).

**`python3 tools/check.py`**: every step PASS (build, render 17 pictures, budgets, mock test, touch 70 of 70, YAML files
7 files, editor script, rules, tickets).

**`gcc -fanalyzer`** (13.3.0), by hand, on every file under `src/` with the compile command of the build (MinSizeRel), and
once more with `-O0`. Nothing was changed because of it.

| File and line | Report | In which run | Assessment |
|---|---|---|---|
| `ui.c:166`, `:246`, `:322` | NULL dereference of `def_of(w)` | both (`-O0` also a second column in 246 and 322) | False: `w->ui` is set only by `widget_build`, after `def_of` gave an entry |
| `png_out.c:57` (`-O0`: `:56`) | use of uninitialized `raw` | both, twice each | False: the loop above writes all `h * (1 + 3w)` bytes |
| `ha.c:546` | NULL dereference of `l` in `ptdl_ha_demo` | `-O0` only | False: the same `ptdl_entity_get` call returned non-NULL in the line above and changes nothing |

Also printed, by plain `-Wall -Wextra` on Ubuntu, not by the analyzer:
- `main.c:340`: `"%s %s"` of touch path and name may be cut in `touch_used[160]`. Possible, harmless (a text for the log
  and the test screen).
- `integrations/aferiy_p280/ui_aferiy_p280.c:123`: `"%s h"` may be cut. Possible only for a number longer than any
  duration of a battery, harmless.

No report is a fault. Recommendation: do not add `-fanalyzer` to the check.

**Not verified:** the workflow itself and CodeQL were not run (no GitHub, and the CodeQL CLI was not installed). So it is
not shown that the extraction sees the build, or that no result points into an LVGL header: the app's files include LVGL's
headers, which CodeQL therefore reads. They lie outside the checkout.

## Functional test

- [x] After the push: the workflow "CodeQL" ends green on GitHub
- [ ] Under Security, Code scanning, the results are there; what it lists is told to the planner, who makes tickets from it
- [x] Under Settings, code security, CodeQL "default setup" is not enabled: with it, GitHub rejects the upload of this workflow
- [ ] The run "Analyze (c-cpp)" names the files of the app as scanned, and no result lies in LVGL

## Log

- 2027-01-01 planner-fable: written as the second part of the maintainer's decision of 2027-01-01 (see T-0092).
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0096
- 2027-01-01 ticket-builder: functional test pending -> pending
- 2027-01-01 ticket-builder: in_progress -> review. CodeQL workflow and docs; build shown on ubuntu:24.04; analyzer reports no fault
- 2027-01-01 wolkstein: finished ticket/T-0096 at 0132f911bc9be5c5914d15c91cf5a074462398aa
- 2027-01-01 planner-fable: reviewed. Read the workflow and the three documentation changes; the row in
  `architecture.md` is outside the scope as written and is right to have. The file parses as YAML
  with the three languages, nothing under `pi_touch_display_light/` changed, and `python3
  tools/check.py` passed in the working tree in all nine steps (touch 70 of 70). Not repeated by
  the planner: the build in a fresh ubuntu:24.04 and the analyzer run. The builder's reasons why
  the five analyzer reports are false were read, not checked against the code. Accepted; `gcc
  -fanalyzer` does not go into the check. Whether CodeQL sees the build shows only on GitHub.
  Before the push the maintainer read out that code scanning is at "needs setup", so the default
  setup is off.
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 planner-fable: functional test, ticked item(s) 1. read by the planner from the public API after the maintainer's push: CodeQL success; Analyze (c-cpp) 137 s, (javascript-typescript) 74 s, (python) 54 s
- 2027-01-01 maintainer: functional test, ticked item(s) 3. the maintainer read out the security overview before the push: code scanning at 'needs setup'; the upload was not rejected (the run is green)

## Result

`.github/workflows/codeql.yaml` analyses the C code (built on the runner, LVGL before the analysis
starts), the editor's script and the Python tools on pushes to `main`, pull requests and weekly;
`building.md` says where the results are and that a finding becomes a ticket. `gcc -fanalyzer`
gave five reports in three files, all judged false by the builder, and stays out of the check.
Not seen yet: a run on GitHub.
