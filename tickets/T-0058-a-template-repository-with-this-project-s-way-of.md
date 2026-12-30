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

Decided by the maintainer on 30 December 2026: the template is a private repository on GitHub, for the maintainer's own projects (software, electronics, mechanical designs, firmware), so no licence question arises. The try on the device becomes the "functional test": a real test, done to a written instruction, on the thing that was made. That is the term at the maintainer's work and fits all of these kinds of project. Planner's proposal for the names: the section `## Functional test`, the key `functional_test` with `none`, `pending` and `confirmed`, the command `tools/tickets.py test T-nnnn pending|confirmed`, and `list --tests`. This repository follows the template: it took over the new name with T-0059. Still to be decided: name and local folder of the new repository. The work happens in the new repository, not here; this ticket only holds the idea and is closed when the template exists.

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

- 2026-12-30 planner-fable: Ideas of the planner for the template, from a talk with the maintainer about what to do differently; each to be decided when the template is written. (1) Rules as checks instead of text where possible: the version equal in all its places, a changelog line present, the context files of a ticket exist, a warning when a file grows past a line limit. (2) Keep test tooling instead of throwing it away: the scripted finger of T-0057 was deleted because its ticket said so, which was the planner's mistake. (3) An independent reviewer agent as the rule for tickets that concern safety, because the planner reviews tickets it wrote itself. (4) Keep the backlog of open functional tests visible and small: one test list per release, a warning in status past a threshold. (5) A version and a changelog for the way of working, and each project notes which one it follows. (6) Collect what the session reviews teach, with simple counts: blocked tickets, review findings, faults found only in the functional test.
- 2026-12-30 planner-fable: Decided by the maintainer on 30 December 2026: the template is named claude-code-projekt-template, and it takes over the list of functional tests on GitHub (T-0065: tools/tickets_github.py, the workflow tests.yaml, testplan --github and --from-issue). The template is private, so reading the issue back needs a token there (GITHUB_TOKEN); say so in its documents. It also takes over T-0062 (independent review, test rounds, tooling kept) and T-0063 (the rules step; its checks for version and map are this app's and become examples or hooks for a project's own rules). Two rules proposed by the planner for the template, from a talk about keeping the process stable over many sessions: when a prompt departs from the process, the agent says so once and then follows the user's decision; the way of working itself changes only through a ticket, never in passing.
- 2026-12-30 planner-fable: decided by the maintainer: the local folder is
  `~/claude-code-projekt-template` in WSL, and the template is English. The repository was
  made there by copying the way of working from this repository at commit 653c457, unchanged,
  as its first commit. The work continues there, by that repository's own tickets: T-0001 (the
  check command as a skeleton), T-0002 (the project's documents as skeletons), T-0003 (the
  rules no longer name this project; the two new rules), T-0004 (a README and a version of the
  way of working). Left as an idea there: collecting counts from the session reviews.

## Result

