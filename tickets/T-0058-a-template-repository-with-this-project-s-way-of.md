---
id: T-0058
title: A template repository with this project's way of working
type: chore
state: draft
tier: standard
created: 2026-12-30
updated: 2026-12-30
depends: []
context: []
commits: []
---

## Goal

Idea of the maintainer of 30 December 2026: the way this project is organised (tickets and sessions with `tools/tickets.py`, planner, builders and reviewer, the split of the rules over `CLAUDE.md` and `docs/`, the agents, skills and hook in `tools/claude/`) should exist as an empty template repository, so that a new project starts with the same structure instead of explaining it to an agent anew each time, with a different outcome each time.

First sorting by the planner, to be confirmed when this is written out. General and to be taken over almost as it is: `tools/tickets.py`, `tickets/` (empty, with the sessions folder), `docs/development/workflow.md`, `builder.md`, `reviewer.md`, `CLAUDE.md`, `CONTRIBUTING.md`, `tools/claude/` without the project's own development skill, the workflow that runs `tools/tickets.py check`. To become skeletons with headings and a few guiding lines: `docs/PROJECT.md` (goals, rules in order, state), `architecture.md`, `decisions.md`, `building.md`, a development skill, a `tools/check.py` that runs only the ticket check until the project has something to build. To be generalised: everything that names this app, the display or Home Assistant; the "functional test" (in other projects: whatever can only be confirmed outside the repository); the rules on changelog, version and release, which belong to this app.

Decided by the maintainer on 30 December 2026: the template is a private repository on GitHub, for the maintainer's own projects (software, electronics, mechanical designs, firmware), so no licence question arises. The try on the device becomes the "functional test": a real test, done to a written instruction, on the thing that was made. That is the term at the maintainer's work and fits all of these kinds of project. Planner's proposal for the names: the section `## Functional test`, the key `functional_test` with `none`, `pending` and `confirmed`, the command `tools/tickets.py test T-nnnn pending|confirmed`, and `list --tests`. Still to be decided: name and local folder of the new repository, and whether this repository later follows the template (taking over the new name too) or the two drift apart. The work happens in the new repository, not here; this ticket only holds the idea and is closed when the template exists.

## Context

_What the builder needs to know: how the affected part works today, decisions already taken,
things that were tried. Name the files to read in `context:` above; they must fit the tier._

## Scope

_What belongs to this ticket, and what explicitly does not._

## Acceptance criteria

- [ ] _An observable result_

## Verification

_How it is checked: commands, what to look at. After the work: what was actually run and what
could not be verified (for example anything that needs the real display)._

## Functional test

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py test T-0058 pending_

## Log

## Result

