---
id: T-0023
title: Quick tickets and learning from blocked tickets
type: chore
state: done
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: [T-0022]
context: [tools/tickets.py, docs/development/workflow.md]
commits: [6be90a4]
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

- [x] `new --quick` produces a ticket that becomes `ready` after filling in goal, context and the files to read
- [x] workflow.md says when a quick ticket is appropriate
- [x] `session show` lists the tickets blocked since the session began, with their reasons
- [x] `log` on a blocked ticket leaves the ticket valid
- [x] `python3 tools/tickets.py check` passes

## Verification

Try the commands in a throwaway copy of the repository (`git clone` of this repository into a scratch directory, then copy your changed files over; a copy without history fails the check, because done tickets name commits), including a ticket that is set to blocked during an open session.

What was run, in a throwaway clone at commit d745235 with `tools/tickets.py` and `workflow.md` copied over (the real checkout was not used for these experiments):

- `new "Fix a typo in the status line" --quick` created T-0029 (tier small, compact template, Scope and criterion pre-filled). `state ready` was refused while goal, context and files were still prompts; after filling them in it became `ready` and `check` passed.
- `new --quick --tier standard` was refused.
- `state T-0023 blocked` during the open session S-2026-12-28-2: `session show` listed T-0023 with its `BLOCKED:` text under "Tickets blocked since 2026-12-28". `session end` printed the same list, then refused for uncommitted changes outside `tickets/` (expected in the clone).
- `log` on the blocked T-0023 added an entry that ends in `Still BLOCKED: ...`; `check` still passed. `test T-0023 pending` without a Functional test section was refused and left the ticket unchanged.
- The date filter: blocked since 2026-12-29 lists nothing; since 2026-12-28 lists T-0023.
- In the real checkout after copying `tools/tickets.py` and `docs/development/workflow.md`: `check` passes (28 tickets, 0 problems).

Not verified: the change is in the ticket tool and docs only, so no app build or render applies. Not verified: a real session with a real planner's work over several days; this is only covered by the date comparison above.

Noticed, for its own ticket: `check` counts a multi-line italic placeholder as filled when only its first line is a placeholder, so a normal ticket with an unfilled two-line Goal can become `ready` (reproduced with a probe ticket in the clone, since dropped).


## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 ticket-builder-small: ready -> in_progress
- 2026-12-28 ticket-builder-small: in_progress -> review. quick tickets (new --quick), workflow.md section, blocked tickets in session show/end, log keeps BLOCKED on blocked tickets; check passes
- 2026-12-28 planner-fable: review -> done. Review passed

## Result

Quick tickets, the blocked report and the log fix are in the tool. Reviewed by the planner: diff read, check run. The builder found that a placeholder spanning two lines counts as filled; that is T-0029.
