---
id: T-0101
title: Split places.c: it is over the limit of 600 lines
type: chore
state: draft
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0099]
context: []
commits: []
---

## Goal

`places.c` is back under the limit of 600 lines that the rules check, by a split along a line that
makes both parts easier to read, with no change in behaviour.

## Context

- With T-0098 the file has 614 lines (584 before); `python3 tools/check.py` reports `WARN rules`.
  T-0099 adds to it. The limit was neither raised nor worked around; the maintainer confirmed on
  2027-01-01 that the size of a file matters and that a split is the answer.
- A candidate line, to be checked against the code as it is after T-0099: what talks to the
  servers and reads their answers (building the query, the transfer, `parse_places`, the Wikipedia
  text) in a file of its own, and the categories, the worker's hand-over and the requests that
  wait in `places.c`. The parsers then also stand alone for the fuzzing of T-0097.
- `docs/development/architecture.md` lists the files with their line counts and says what goes
  where; it changes with the split.
- `ui_places.c` should be looked at with it: say how far it is from the limit.

## Scope

To be written after T-0099, when the file has its shape.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Log

- 2027-01-01 planner-fable: draft written when T-0098 took the file over the limit.

## Result
