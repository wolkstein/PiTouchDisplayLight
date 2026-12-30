---
id: T-0022
title: Track what still has to be tried on the device
type: chore
state: done
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [tools/tickets.py, docs/development/workflow.md, docs/development/builder.md, docs/development/reviewer.md]
commits: [8743d9a]
---

## Goal

Much of this project can only be confirmed on the real display. Today a ticket is `done` while its Verification text says that part of it was never tried on the device, and nobody sees the sum of these open checks. Make them a tracked state, so that the maintainer gets a list of what to try.

## Context

Tickets are Markdown files with a small front matter, parsed and checked by `tools/tickets.py` (class `Doc`, function `check_ticket`). `done` is final by design; a pending functional test must not reopen a ticket, it is a second, independent piece of information.

The done tickets that name something not confirmed on the device, as of 28 December 2026: T-0005 (tap on the dark display), T-0006 (place name with a real entity), T-0007 (start failures after a Home Assistant restart), T-0010 (fallback after ten seconds), T-0011 (forced exit path), T-0013 (warning for measurement sources, state across a restart), T-0014 (memory use).

## Scope

- A front matter key `functional_test` with the values `none` (default when the key is absent), `pending`, `confirmed`.
- A section `## Functional test` that lists what the maintainer has to try, one checklist item each. Required and non-empty when `functional_test` is `pending` or `confirmed`; all items ticked when `confirmed`. The section is optional otherwise, and existing tickets without it stay valid.
- `status` lists the tickets with `functional_test: pending` under a heading of their own, and `list --tests` shows them with their open items.
- A command `test T-nnnn confirmed|pending [-m note] [--who NAME]` that sets the key, writes a log entry and refuses `confirmed` while items are unticked.
- The template of `new` gets the section with a one-line hint.
- Set `pending` and write the section for the seven tickets named under Context, taking the items from their Verification text. Do not change anything else in them.
- Document it in workflow.md (states), builder.md (the builder fills the section) and reviewer.md.

Not in scope: any change to the meaning of `done`.

## Acceptance criteria

- [x] A ticket can be done with `functional_test: pending`, and the check accepts it
- [x] `confirmed` is refused while an item of the Functional test section is unticked
- [x] `status` shows the tickets that wait for a try on the device
- [x] The seven tickets named in the context carry their open functional tests
- [x] Tickets without the key or the section are still valid
- [x] `python3 tools/tickets.py check` passes

## Verification

Run the commands in a throwaway copy of the repository (copy the tree, `git init`, commit) so that experiments do not touch the real tickets; then apply the real changes and run `python3 tools/tickets.py check` and `status`.

Run on 28 December 2026 by ticket-builder.

- Throwaway copy: the copy made as described above (tree without history, `git init`) reports
  22 missing commit ids for the done tickets, so it cannot show how done tickets behave. A
  second copy (`git clone` plus the working files) was used; `check` there: 0 problems.
- There: `test T-0013 confirmed` refused with one and with two items unticked, file
  unchanged; accepted with all ticked, log entry written (a two-line `-m` becomes one line).
- A new ticket went ready, `test pending`, in_progress, review, done; `check` passed.
- `check` reports a hand-edited `confirmed` with unticked items, an unknown value, a second
  Functional test section, an item without checkbox. `test` refuses a ticket without the
  section, also one whose section holds only the template's hint.
- `list --tests` (alone and with `--state`), and `status`, show the pending tickets.
- On a blocked ticket `test` repeats the BLOCKED reason in its log entry, so that the rule
  for the last log entry of a blocked ticket still holds; that rule is unchanged.
- Real tickets: the diff of the seven tickets is only the added key and section. They were
  edited by hand, not with `test`, which would also have written a log entry.
- `python3 tools/tickets.py check` and `status` on the real tree: 28 tickets, 0 problems; seven tickets listed as waiting.

Not verified: the CI job. Nothing here needs the device; the listed functional tests are all
still to be tried.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 ticket-builder: ready -> in_progress
- 2026-12-28 ticket-builder: in_progress -> review. functional_test key, section, test command, list --tests and status; seven tickets set to pending
- 2026-12-28 planner-fable: review -> done. Review passed

## Result

Functional tests are tracked beside the state. Reviewed by the planner: diff read, `list --tests` and `check` run on the real tree. Accepted beyond the ticket text: the check rejects a second Functional test section and items without a checkbox; a failed try gets a new ticket. Follow-ups noted for later: `log` on a blocked ticket breaks the BLOCKED rule; throwaway copies must be made with `git clone`; T-0009 lacks a functional test for the dark theme.
