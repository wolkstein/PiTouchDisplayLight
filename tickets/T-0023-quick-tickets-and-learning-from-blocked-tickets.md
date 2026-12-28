---
id: T-0023
title: Quick tickets and learning from blocked tickets
type: chore
state: ready
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: [T-0022]
context: [tools/tickets.py, docs/development/workflow.md]
commits: []
---

## Goal

Two small improvements to the ticket routine. First, a one-line fix must not need a page of ticket, or the routine will be bypassed. Second, every blocked ticket means that the ticket lacked context; the session review should collect these cases so that tickets get better over time.

## Context

`tools/tickets.py new` writes a template whose sections hold placeholder text in italics (`_..._`), which the check treats as empty (`PLACEHOLDER`, `filled`). A ticket needs Goal, Context, Scope and acceptance criteria to become `ready`. Blocked tickets carry a log entry containing `BLOCKED:`; log entries look like `- 2026-12-28 name: text`. Sessions are files in `tickets/sessions/` with the sections Plan and Review; `cmd_session` implements start, end and show.

## Scope

- `new --quick "Title"`: creates a ticket of tier `small` with a compact template: each section holds a short prompt line instead of a paragraph, Scope is pre-filled with `Only what the goal says.`, and one acceptance criterion is pre-filled with the title. Everything else, including the review, stays as for any ticket.
- workflow.md says when a quick ticket is appropriate: one place in one file, no design decision, nothing a user has to learn; when in doubt a normal ticket.
- `session end` and `session show` print the tickets that were blocked on or after the session's date, each with its `BLOCKED:` text. The session template's Review hint asks to say for each what was missing in the ticket. Nothing is enforced beyond printing.
- `log` on a blocked ticket: a plain entry would break the rule that the last log entry of a blocked ticket says `BLOCKED:`. Carry the reason along as `cmd_device` already does (share the code), found by the builder of T-0022.

Not in scope: statistics over time, changes to states.

## Acceptance criteria

- [ ] `new --quick` produces a ticket that becomes `ready` after filling in goal, context and the files to read
- [ ] workflow.md says when a quick ticket is appropriate
- [ ] `session show` lists the tickets blocked since the session began, with their reasons
- [ ] `log` on a blocked ticket leaves the ticket valid
- [ ] `python3 tools/tickets.py check` passes

## Verification

Try the commands in a throwaway copy of the repository (`git clone` of this repository into a scratch directory, then copy your changed files over; a copy without history fails the check, because done tickets name commits), including a ticket that is set to blocked during an open session.

## Log

- 2026-12-28 planner-fable: draft -> ready

## Result

