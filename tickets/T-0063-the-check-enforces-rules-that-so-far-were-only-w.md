---
id: T-0063
title: The check enforces rules that so far were only written down
type: chore
state: in_progress
tier: standard
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/building.md, docs/development/architecture.md, docs/development/workflow.md, tools/check.py, tools/check/budgets.json, pi_touch_display_light/CHANGELOG.md, pi_touch_display_light/config.yaml]
commits: []
---

## Goal

Rules that so far live only in documents become checks, because what `tools/check.py` checks is never forgotten and what is only written down depends on the attention of whoever works. Asked for by the maintainer on 30 December 2026; goes into this repository first and from here into the template repository (T-0058).

## Context

- `tools/check.py` runs steps (build, render, budgets, mock test, YAML files, editor script, tickets), each reported as PASS or FAIL. Limits are in `tools/check/budgets.json`.
- A version bump touches four places that must agree: `version` in `pi_touch_display_light/config.yaml`, `PTDL_VERSION` in `pi_touch_display_light/src/ptdl.h`, the first `## x.y.z` heading of `pi_touch_display_light/CHANGELOG.md`, and the heading `## State (version x.y.z, ...)` in `docs/PROJECT.md`. Nothing checks this today.
- `docs/development/architecture.md` is the map by which the planner chooses the context of a ticket; it names every source file with its size. Nothing checks that a new file is on the map.
- Large files overload an agent: the split of `ui.c` into one module per widget (T-0028) was made for this reason. Sizes on 30 December 2026: `ha.c` 584 lines, `places.c` 545, `main.c` 497, `tools/check.py` 419, `web/editor.html` 368 (long lines), `tools/tickets.py` 1130.
- That the files named under `context:` of a ticket exist, and fit its tier, is already checked by `tools/tickets.py check`.

## Scope

1. A new step `rules` in `tools/check.py`, also run with `--quick`, that fails when
   - the four places of the version do not agree (the message names each place and what it holds);
   - a file `pi_touch_display_light/src/**/*.c` is not named in `docs/development/architecture.md`.
2. The same step warns, without failing, when a file is longer than its limit. A third kind of line besides PASS and FAIL, `WARN`, shown in the summary; the exit code stays 0. The limits are in `tools/check/budgets.json`: a default of 600 lines for the files under `pi_touch_display_light/src/`, `pi_touch_display_light/web/` and `tools/` (`.c`, `.h`, `.html`, `.py`), and an entry of its own for `tools/tickets.py` (1300), so that growth beyond a limit needs a deliberate change of the number. The warning says what to do: split the file, or raise its limit with a reason in the commit.
3. `docs/development/building.md` describes the step; `workflow.md` or `architecture.md` says in one sentence that a file near its limit is a reason for a ticket that splits it.

Not in scope: `tools/tickets.py`; a check for a changelog line by comparing commits; fixing the line counts in `architecture.md`; splitting any file.

## Acceptance criteria

- [ ] The step passes on the repository as it is
- [ ] Each failure was provoked once in a throwaway copy and is reported with a message that names the place: a version changed in one of the four places, each in turn; a new `.c` file that the map does not name
- [ ] A file over its limit gives WARN and exit code 0; shown once with a lowered limit
- [ ] `python3 tools/check.py` passes

## Verification

_To be filled in after the work._

## Log

- 2026-12-30 wolkstein: draft -> ready. Asked for by the maintainer; written out by the planner
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0063

## Result

