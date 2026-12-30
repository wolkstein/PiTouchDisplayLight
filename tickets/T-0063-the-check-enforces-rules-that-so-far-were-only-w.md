---
id: T-0063
title: The check enforces rules that so far were only written down
type: chore
state: done
tier: standard
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/building.md, docs/development/architecture.md, docs/development/workflow.md, tools/check.py, tools/check/budgets.json, .github/workflows/check.yaml, pi_touch_display_light/CHANGELOG.md, pi_touch_display_light/config.yaml]
commits: [b940072]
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
   - a file `pi_touch_display_light/src/**/*.c` is not named in `docs/development/architecture.md`. Named means: its file name, with or without `.c`, stands there as a whole word (the widget table names modules without the ending). The file of the integration widget is not named today, only its folder: add `ui_aferiy_p280` to its row in the table of integration widgets, so that the rule stays simple and a second file in such a folder is noticed.
2. The same step warns, without failing, when a file is longer than its limit. A third kind of line besides PASS and FAIL, `WARN`, shown in the summary; the exit code stays 0. The limits are in `tools/check/budgets.json`: a default of 600 lines for the files under `pi_touch_display_light/src/`, `pi_touch_display_light/web/` and `tools/` (`.c`, `.h`, `.html`, `.py`), and an entry of its own for `tools/tickets.py` (1300), so that growth beyond a limit needs a deliberate change of the number. The warning says what to do: split the file, or raise its limit with a reason in the commit.
3. `docs/development/building.md` describes the step; `workflow.md` or `architecture.md` says in one sentence that a file near its limit is a reason for a ticket that splits it.

4. `architecture.md` says that a version bump touches three places; it is four, with `docs/PROJECT.md`. Correct the sentence and name the check.
5. `.github/workflows/check.yaml` runs only on changes to the app, the tools and itself: add `docs/PROJECT.md` and `docs/development/architecture.md` to its paths, since the new step reads them.

Not in scope: `tools/tickets.py`; a check for a changelog line by comparing commits; fixing the line counts in `architecture.md`; splitting any file.

## Acceptance criteria

- [x] The step passes on the repository as it is
- [x] Each failure was provoked once in a throwaway copy and is reported with a message that names the place: a version changed in one of the four places, each in turn; a new `.c` file that the map does not name
- [x] A file over its limit gives WARN and exit code 0; shown once with a lowered limit
- [x] `python3 tools/check.py` passes

## Verification

- `python3 tools/check.py` (full run) on the repository: `PASS` for all steps, `PASS  rules` among them, exit code 0.
- Each failure and the warning, provoked in copies of `pi_touch_display_light/`, `docs/` and `tools/` outside the repository, running the step function of the copied `check.py` through its `report`; each failure gave exit code 1:
  - version 0.7.1 in `config.yaml`, in `ptdl.h`, in the changelog heading and in the State heading of `PROJECT.md`, each in turn: `FAIL  rules`, "the version does not agree; write the same one in all four places:" and one line per place with what it holds, e.g. `pi_touch_display_light/config.yaml, version: 0.7.1` beside `... PTDL_VERSION: 0.7.0`
  - State heading without a version: the same, with `docs/PROJECT.md, ## State (version ...) heading: not found`
  - new `src/ui_clock.c`: `pi_touch_display_light/src/ui_clock.c is not named in docs/development/architecture.md; add it to the map`; the same message for a second file `src/integrations/aferiy_p280/aferiy_data.c`
  - default limit 550: `WARN  rules`, `pi_touch_display_light/src/ha.c: 584 lines, the limit is 550; split the file, or raise its limit in tools/check/budgets.json with a reason in the commit`, exit code 0
  - limit of `tools/tickets.py` 1000: `WARN  rules`, `tools/tickets.py: 1130 lines, the limit is 1000; ...`, exit code 0
  - failure and warning together: `FAIL  rules`, the failure and below it `warning: ...`
  - `default` missing in `budgets.json`: `FAIL  rules`, `cannot read the line limits: KeyError('default')`
- `python3 tools/check.py --quick` in a throwaway clone with the default limit 550: `WARN  rules` among the `PASS` lines of the other steps, exit code 0.
- Not verified: that GitHub runs the workflow for a commit that only changes `PROJECT.md` or `architecture.md`; it shows at the first such push.
- Limit of the map rule: a name counts wherever it stands as a whole word, so a new file with a common name (`map.c`, say) would pass on the prose alone.

## Log

- 2026-12-30 wolkstein: draft -> ready. Asked for by the maintainer; written out by the planner
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0063
- 2026-12-30 ticket-builder: in_progress -> blocked. BLOCKED: What is wrong: the map does not name every source file, so the step cannot both fail on an unnamed src/**/*.c and pass on the repository as it is. Of 19 .c files, integrations/aferiy_p280/ui_aferiy_p280.c is not named in docs/development/architecture.md under any reading (the map has only the folder aferiy_p280, lines 104 and 146); 8 more (ui_bar, ui_energy, ui_gauge, ui_number, ui_places, ui_trip, ui_value, ui_weather) appear only without the .c, so with the literal file name 9 are missing. What I tried: searched the map for both forms of every name; no code or document changed. What I need: a decision on what counts as named. Proposal: a file counts when its name without .c (or with it) stands in architecture.md as a whole word, and the planner allows adding ui_aferiy_p280 to the row of the integration table (or decides that naming the folder integrations/<name> covers its files).
- 2026-12-30 planner-fable: blocked -> in_progress. Answer of the planner: named means the file name with or without .c as a whole word; add ui_aferiy_p280 to its row of the map. The sentence about three places and the paths of the check workflow are now in scope (points 4 and 5)
- 2026-12-30 ticket-builder: in_progress -> review. Step rules in tools/check.py (version in four places, every .c file on the map, WARN for long files), with its line limits, documents and workflow paths
- 2026-12-30 wolkstein: finished ticket/T-0063 at 0c3b610cb1b82e210afecbdf1af374a59182ab8c
- 2026-12-30 planner-fable: review -> done. Reviewed by the planner: diff read, check run after the merge

## Result

Built by ticket-builder, who first stopped because the ticket contradicted the map (the planner's fault: it had not looked how the map names files); reviewed by the planner on 30 December 2026: the whole diff read; `python3 tools/check.py --quick` run on `main` with this change and T-0062 together, all steps pass, `tools/tickets.py` is at 1231 of 1300 lines. The provoked failures and warnings were run by the builder in throwaway copies and not repeated. Known and accepted: a file whose name is a common word would count as named wherever the word stands. Not verified: that GitHub runs the workflow for a commit that changes only `PROJECT.md` or `architecture.md`.
