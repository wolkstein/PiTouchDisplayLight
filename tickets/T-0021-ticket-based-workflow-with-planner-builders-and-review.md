---
id: T-0021
title: Ticket-based workflow with planner, builders and review
type: chore
state: done
tier: complex
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [docs/PROJECT.md, docs/development/workflow.md, docs/development/builder.md, docs/development/reviewer.md, docs/development/building.md, docs/development/architecture.md, tools/tickets.py, CLAUDE.md]
commits: [56f0efe]
---

## Goal

The first two days of development happened in one long conversation. That does not scale: what
was decided lives in a chat, and a growing project no longer fits one context window. Put the
development on a footing that is documented in the repository and works for the maintainer,
for contributors and for AI agents: every task a self-contained ticket, sessions with a plan
and a review, and rules that can be checked automatically.

## Context

Requirements stated by the maintainer on 28 December 2026:

- Every task becomes a build ticket that carries its own context, sized so that one agent can
  do it within its context window. The planner is always the most capable model (Fable or
  Opus); each ticket is assigned by complexity to an agent of matching capability.
- Agents are expected to report problems back to whoever assigned the ticket, so that the
  problem is solved together. No solo runs and no shortcuts that leave the best practice, for
  example because context was missing in a growing project.
- Tickets live in a Python system that can be checked automatically and tracks their states.
- Every session starts with a short planning phase and ends with a review and a clean commit
  state. Whoever left a session without a review is reminded at the start of the next one, and
  the review is caught up then.
- The rules are part of the repository, so that community contributors can apply them too.
- Everything is in English. AI-assisted development is welcome, with rules, review and
  thorough debugging.
- Project goals in order of priority: (1) simplicity and low memory use, (2) robustness and
  little CPU time, (3) the Home Assistant security rating.
- The work already done is to be carried over into tickets.

## Scope

- `tools/tickets.py`: create, list, move and check tickets and sessions; standard library only.
- `docs/PROJECT.md`, `docs/development/workflow.md`, `builder.md`, `architecture.md`.
- `CLAUDE.md` and `CONTRIBUTING.md`. `.claude/` stays out of the repository (decided by the
  maintainer): the rules live in `CLAUDE.md` and `docs/`; agents, skills and a session-start
  hook are kept as templates in `tools/claude/` and installed locally with
  `tools/tickets.py claude-setup`.
- A CI job that runs the check.
- Tickets for the work up to version 0.5.2 and for the known open points.

Not in scope: any change to the app itself; unit tests for the ticket tool; the mock Home
Assistant server (T-0017).

## Acceptance criteria

- [x] `python3 tools/tickets.py check` verifies all tickets and sessions and passes
- [x] A ticket cannot become ready without goal, context, scope, acceptance criteria and existing context files within its tier's budget
- [x] A blocked ticket has to say what blocks it; a done ticket needs ticked criteria, a result and commits that exist
- [x] A new session cannot be started while an earlier one has no review
- [x] `CLAUDE.md` makes Claude Code read the status at the start of a session, and the optional hook shows it automatically
- [x] Goals and rules of the project are written down in their order of priority, short enough to be read first by every agent
- [x] Roles, tiers, escalation, review, debugging and the session routine are documented for people and agents
- [x] Builder agents for three tiers and a reviewer agent can be installed with one command
- [x] The finished work is recorded in tickets, with what was and was not verified on the device
- [x] CI runs the check on every push and pull request

## Verification

Run on 28 December 2026:

- `python3 tools/tickets.py check`: 21 tickets, no problems.
- In a throwaway copy of the repository: a new draft was refused the state `ready` (no
  acceptance criteria, scope or context); a ticket whose context file was missing was refused
  `in_progress`; `blocked` without a message was refused; a second `session start` was refused
  while a session was open; `session end` was refused while the check reported problems.
- `python3 tools/tickets.py claude-setup` installed eight files into `.claude/`, and a second
  run kept them all.
- `.github/workflows/tickets.yaml` parses as YAML.

Not verified:

- The CI job has not run yet; it runs with the first push.
- The session-start hook and the installed agents and skills were not loaded by a fresh Claude
  Code session; that needs a restart in this folder.
- No agent has built a ticket under these rules yet. The first real ticket (T-0017 is a good
  candidate) will show whether tickets written this way carry enough context.
- This ticket was built by the planner and needs the maintainer's review, as the rules demand.

## Log

- 2026-12-28 planner-fable: ready -> in_progress. Built in the planning session itself, at the maintainer's request
- 2026-12-28 planner-fable: in_progress -> review. Tool, docs, templates and backfilled tickets are in place; see Verification for what is not confirmed
- 2026-12-28 maintainer: review -> done. Accepted in conversation on 28 December 2026

## Result

The workflow, its tool, the documents and the backfilled tickets are in the repository. The
maintainer read the summary on 28 December 2026 and accepted it. Improvements suggested right
after are tickets T-0022 to T-0028.
