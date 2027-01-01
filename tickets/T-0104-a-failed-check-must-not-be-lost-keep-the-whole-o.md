---
id: T-0104
title: A failed check must not be lost: keep the whole output of check.py
type: docs
state: draft
tier: small
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: []
commits: []
---

## Goal

When a run of `python3 tools/check.py` fails, what failed is known afterwards, also when the run
was started by an agent that shows only the end of the output.

## Context

- 2027-01-01, T-0099: the builder's first full run on the final sources failed one touch case (70
  of 71). The output had been cut with `tail`, so the name of the case and its log were lost; the
  builder had first logged "passes" without reading the result and corrected that himself. All
  later runs passed (a full run and 8 rounds by the builder, 3 under full load; two full runs by
  the planner), so the cause could not be found: the change, a case that depends on timing, or the
  machine.
- The same day the planner lost a failed `tickets.py state` behind `| tail` and committed after
  it.
- `tools/test_touch.py` already prints the name, the problems and the log of a failed case; the
  loss is in how the run is started, not in the tool.
- Ways, to be settled: a rule in `builder.md` and `building.md` (write the whole output to a file
  outside the repository, read the result lines and the exit code, never pipe a check through
  `tail` or `head`); and, or instead, `check.py` itself always writing its whole output and the
  logs of failed cases to a folder it names in its last line, so that no rule is needed.
- If a touch case fails again without a cause: it goes into this ticket with its name and log.

## Scope

To be settled.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Log

- 2027-01-01 planner-fable: draft written after the lost failure in T-0099.
- 2027-01-01 planner-fable: the maintainer names a possible cause of the lost failure: the development
  machine sometimes changes between two networks on its own. The touch cases run their containers
  with the host's network and talk to a mock on the machine itself; whether a change of the
  network can disturb that under WSL is not shown. A guess, recorded as one.
- 2027-01-01 planner-fable: more from the maintainer: the machine is on a wired network too, and he has
  seen short drop-outs of connections inside WSL at such changes before. That makes the guess
  more likely and still does not show it.

## Result
