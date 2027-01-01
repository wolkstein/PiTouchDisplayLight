---
id: T-0106
title: Say which tests a builder runs while building and which before handing in
type: docs
state: ready
tier: small
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/development/builder.md, docs/development/building.md, docs/development/reviewer.md, docs/development/workflow.md]
commits: []
---

## Goal

A builder knows which checks belong to which moment: quick and to the point while building,
everything once on the final sources before handing in. Today each builder decides that for
himself, mostly by running everything several times.

## Context

- Agreed with the maintainer on 2027-01-01:

  | Moment | What runs |
  |---|---|
  | While building | `python3 tools/check.py --quick`, the touch cases of the part being changed (`tools/test_touch.py CASE ...`), and the ticket's own runs |
  | Before handing in, on the final sources | `python3 tools/check.py` in full and `python3 tools/check.py sanitize`; `python3 tools/check.py fuzz` when a parser or what it feeds is touched |
  | At the review | the full `python3 tools/check.py` once, by the planner or the reviewer, on what goes to `main` |
  | After the push | GitHub runs all of it again |

- Why not everything all the time: a full run takes two to three minutes, the sanitizer mode and
  the fuzzing more; most cases have nothing to do with the change. Why not everything only at the
  end: a fault that comes in early and shows late is hard to assign.
- A change after the full run (a text, a comment) needs the full run again only if it touches
  what the checks read; say in the report what ran on which commit.
- The rule that `check.py` must pass before a ticket goes to review, and is run at a review, stays
  (`CLAUDE.md`, `builder.md`, `reviewer.md`); this ticket says what "the check" is at each moment
  since there are three modes.
- T-0104 (keep the whole output of a check) and the ticket for image names per working tree
  belong to the same round.

## Scope

1. `building.md`: the table, with the commands.
2. `builder.md` and `reviewer.md`: a sentence each that points to it; no second copy of the table.
3. `CLAUDE.md` if its line on `check.py` becomes wrong.

## Acceptance criteria

- [ ] The table stands once; the other documents point to it
- [ ] The three modes of `check.py` each have their moment
- [ ] `python3 tools/check.py` passes

## Verification

The documents read as a builder would: is it plain what to run when.

## Log

- 2027-01-01 planner-fable: written after the maintainer's question and his yes.
- 2027-01-01 planner-fable: draft -> ready

## Result
