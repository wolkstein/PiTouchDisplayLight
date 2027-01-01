---
id: T-0082
title: A read of the whole code for faults
type: investigation
state: in_progress
tier: complex
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/reviewer.md]
commits: []
---

## Goal

The maintainer asks, on 1 January 2027, for one read of the whole code while it is still small
(about 4200 lines of C and the editor's one file): is anything conspicuous, is there a fault that
the reviews of single tickets did not see because each looked at one change only.

## Context

- Every change so far was reviewed as a change. Nobody has read the program as a whole since it
  grew from one file to its modules.
- This is not the outside look of T-0078: the readers here are models of the same family as the
  builders. It finds what a fresh read finds; it does not replace T-0078.
- What to look for is the list under "Correct" in `docs/development/reviewer.md`, and the traps in
  `docs/development/architecture.md`, "Things that are easy to get wrong".

## Scope

1. Three readers, each with a part of the code and no knowledge of the tickets: (a) `main.c`,
   `ha.c`, `ws.c`; (b) `web.c`, `config.c`, `places.c`, `web/editor.html`; (c) `ui.c`, every
   `ui_*.c`, `integrations/`. Each reports findings with file and line, the input or state that
   leads to the fault, and how sure it is. Style is not a finding.
2. The planner checks every finding against the code before it counts, and sorts: a fault (a ticket
   each, or one for several small ones), a doubt to be tried, not a fault (with the reason).
3. Nothing is changed in the code by this ticket.

## Acceptance criteria

- [ ] Every source file of the app was read by a reader
- [ ] Every finding is checked by the planner and sorted, with the reason
- [ ] Each fault has a ticket

## Verification

The list of findings in this ticket, each with where it is, what the planner saw in the code, and
the ticket it went to.

## Functional test

_None._

## Log

- 2027-01-01 planner-fable: written on the maintainer's wish.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 planner-fable: ready -> in_progress

## Result
