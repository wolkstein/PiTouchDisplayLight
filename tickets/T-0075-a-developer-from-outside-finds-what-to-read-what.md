---
id: T-0075
title: A developer from outside finds what to read, what to install and how to contribute
type: docs
state: draft
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [CONTRIBUTING.md, docs/development/workflow.md, docs/development/building.md, docs/development/first-session.md, docs/development/architecture.md]
commits: []
---

## Goal

A developer who is not the maintainer should find in the repository what to read first, what
has to be installed, and how a contribution gets in. Remarks of an outside reader, given to the
planner by the maintainer on 30 December 2026; each was checked against the repository and is
true.

## Context

- `CONTRIBUTING.md` lists three documents to read (`PROJECT.md`, `workflow.md`,
  `architecture.md`). `docs/development/building.md`, which says how to build and check, is
  not among them; it is linked only from `architecture.md` and `CLAUDE.md`.
- What must be installed stands deep in `building.md` (below the table of the steps of
  `tools/check.py`): Docker on Linux, Python 3.8 or newer, the network for the YAML step.
  Nothing is said about macOS or Windows. Known: the maintainer works on Windows inside WSL;
  the check needs Docker on Linux because its containers use the host network; macOS is untried.
  `docs/development/first-session.md` (T-0072) has a table of what must be installed, for a
  session with Claude Code.
- The way of working is written for the maintainer with AI agents. `workflow.md`, "For
  contributors without Claude Code", is one sentence. Not answered anywhere: whether an outside
  contributor needs a ticket for a typo, has to open a session, and who sets tier and review.
- `.github/` holds only `workflows/`: no templates for issues or pull requests. A template
  would show the rule "no entity names, places or raw logs of a private installation" where a
  report is written.

## Scope

1. `CONTRIBUTING.md`: `building.md` in the list of documents to read.
2. `building.md`: a short part "What you need" at its top (Docker on Linux, Python 3.8 or
   newer with the standard library only, the network; Windows through WSL; macOS untried).
3. `CONTRIBUTING.md` and `workflow.md`: the way for outside contributions, as the maintainer
   decides (open, see the log).
4. `.github/ISSUE_TEMPLATE/` (a fault, an idea) and `.github/pull_request_template.md`, short,
   each with the privacy rule and, for a fault, the version and the log lines that concern the
   display. `architecture.md` names them.

Not part of it: how to test a build on one's own hardware (T-0076).

## Acceptance criteria

- [ ] _To be written when the maintainer has decided point 3_

## Verification

_To be written with the plan._

## Functional test

_To be written with the plan (the templates show only on GitHub)._

## Log

- 2026-12-30 planner-fable: drafted. Open for the maintainer: the rule for small outside
  contributions. Planner's proposal: a pull request for a typo or one sentence needs no ticket
  from its author; the maintainer writes a quick ticket when taking it over, so that the rule
  "nothing without a ticket" holds in `main`. Anything larger starts with an issue or a ticket.
  Sessions are the maintainer's sittings and are not asked of a contributor. Tier and kind of
  review are set by the maintainer or the planner.

## Result
