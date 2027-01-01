---
id: T-0107
title: check.py uses docker image names of its working tree, so that two checks can run at once
type: chore
state: draft
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/development/building.md, docs/development/workflow.md, tools/check.py, tools/test_touch.py, tools/test_app.py, tools/fuzz.py]
commits: []
---

## Goal

Two checks can run at the same time on one machine, one per working tree, without one rebuilding
the images the other is running.

## Context

- All runs of `tools/check.py` and of the test scripts use the same docker tags
  (`pi-touch-display-light:build`, `:check`, `:dev`, `:touch`, `:sanitize`, `:fuzz`), whatever tree
  they start from. On 2027-01-01, with two builders and the planner at work: a builder found the
  `:build` image holding another tree's sources after his run and could not count that run; the
  planner put his acceptance runs in a row and waited for builders to end; builders compared
  checksums of files in the images to be sure what they had tested.
- A way: a suffix from the working tree (the ticket id for `.worktrees/T-nnnn`, none for the main
  checkout, so that nothing changes there and on GitHub), in one place that all scripts read;
  `finish --cleanup` removes the images of its tree. The sanitizer and fuzz Dockerfiles copy from
  `pi-touch-display-light:build` by name: that name must follow (a build argument).
- Container names of the touch cases already carry a process id; look for other shared names
  (ports of the mocks, folders in `/tmp`).
- Disk space: each tree would hold about 1.5 GB of images while it lives; say what a tree costs
  and that `--cleanup` gives it back.
- `docs/development/workflow.md`, "Working trees", and `building.md` say what is shared today.

## Scope

To be settled: the suffix, the clean-up, and what the documents say.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Log

- 2027-01-01 planner-fable: draft written after the maintainer's yes.

## Result
