---
id: T-0062
title: The ticket tool knows independent reviews and helps with a round of functional tests
type: chore
state: done
tier: standard
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/workflow.md, docs/development/builder.md, docs/development/reviewer.md, CLAUDE.md, tools/tickets.py, tools/claude/agents/ticket-reviewer.md]
commits: [2f62b73]
---

## Goal

Three changes to the way of working, asked for by the maintainer on 30 December 2026 after a talk about what the planner would do differently; they go into this repository first and from here into the template repository (T-0058):

1. A ticket that concerns safety is reviewed by someone who did not write it: the `ticket-reviewer` agent, with the planner deciding. So far the planner reviews tickets it wrote itself and is tied to its own specification.
2. The open functional tests are kept visible and can be worked through as one round: 15 tickets wait today, and the longer the list, the harder a late finding is to place.
3. Tooling a builder makes to verify its work is not thrown away unseen.

## Context

- `tools/tickets.py` holds everything about tickets: the front matter keys, `check_ticket` with the rules, `cmd_list` (with `--tests`), `cmd_test` (sets `functional_test` to `pending` or `confirmed`; `confirmed` is refused while an item is unticked), `cmd_status`, the ticket template. Items of a functional test are ticked by editing the ticket file by hand.
- `docs/development/workflow.md` describes roles, states, the functional test, review, and starting and ending a session; `reviewer.md` is what a reviewer follows; `builder.md` what a builder follows; `CLAUDE.md` holds the short form ("Review and debugging are not optional").
- The reviewer agent (`tools/claude/agents/ticket-reviewer.md`) reports and does not write; the planner records.
- In T-0057 a builder made a scripted finger to try cancel paths and deleted it, because the ticket said that nothing of it goes into the repository. That was the planner's instruction and a loss (T-0050 now takes it in).

## Scope

1. **Independent review.**
   - New front matter key `review`, with `planner` (also when absent) or `independent`. The template for a new ticket holds it with `planner`.
   - `check`: any other value is a problem; a ticket with `review: independent` in state `done` needs a section `## Review` with content: the verdict and findings of the reviewer, and what the planner decided about each finding.
   - `list` and `status` mark such a ticket while it waits for its review, so that the planner cannot overlook it.
   - `workflow.md`, `reviewer.md` and the line in `CLAUDE.md`: the planner sets `review: independent` when it writes a ticket whose fault could switch a real load, lose data, send data out of the device, or lower the security rating; in doubt, set it. Such a ticket is reviewed by the `ticket-reviewer` agent (or a person other than builder and planner), who gets the ticket and the change and not the planner's opinion of it. The planner decides and writes the `## Review` section.
2. **A round of functional tests.**
   - `python3 tools/tickets.py testplan [--title TEXT]` prints one Markdown document: a heading, then every ticket with open items (id, title, its unticked items numbered as in the ticket, each with a checkbox), newest ticket first, and a last line with the counts. It is generated and never stored: the tickets stay the only place where a result is recorded.
   - `python3 tools/tickets.py test T-nnnn tick N [N ...] [-m "note"] [--who NAME]` ticks items of the Functional test section by their number, writes a log entry, and says when all are ticked and `test T-nnnn confirmed` can follow. A number that does not exist, or an item already ticked, is an error and changes nothing. `untick` is not needed.
   - `status` adds one line when more than 10 tickets wait for a functional test: that a round is due, and the `testplan` command.
   - `workflow.md`: under "Functional test", how a round goes (testplan, try, tick with the command or report to the planner, confirm); under "Ending a session", that the planner offers the test plan when a release is about to be pushed.
3. **Tooling of a builder.** `builder.md`, under "When you are finished": tooling you made to verify (a script, a test build, a harness) is named in the report with where it lies and what it can do, and is left in place outside the repository; the planner decides whether it becomes part of the repository through a ticket. `workflow.md`, where it tells the planner how to write a ticket: do not tell a builder to delete such tooling.

Not in scope: `tools/check.py`; changing the `review` key of any existing ticket; the template repository; the app.

## Acceptance criteria

- [x] `review: independent` is checked as described: a done ticket without a `## Review` section is reported, with it it passes; all existing tickets pass unchanged
- [x] `testplan` lists the same tickets and open items as `list --tests`, as Markdown with checkboxes
- [x] `test T-nnnn tick N` ticks the named item, logs it, refuses a wrong number and an already ticked item
- [x] `status` shows the line about a round when more than 10 tickets wait
- [x] The documents and `CLAUDE.md` describe all three changes
- [x] `python3 tools/tickets.py check` and `python3 tools/check.py --quick` pass

## Verification

Tried on 30 December 2026 in throwaway clones of this branch with the changed `tools/tickets.py`, outside the repository:

- `check` on the existing tickets: 63 tickets, 7 sessions, 0 problems.
- `review: independent`: a done ticket without `## Review`, and one with only a placeholder there, was reported; with a verdict it passed. `review: nobody` was reported. `state T-0024 done` was refused without the section and accepted with it. `list` and `status` marked a ticket in `review` with the key and not one without it. `new` and `new --quick` write `review: planner`.
- `testplan`: 15 tickets with 38 open items; ids and item texts compared equal to `list --tests` (no difference). Numbers are those of the ticket (T-0041 starts at 2). `--title` replaces the heading. A ticket with all items ticked but not confirmed is named in the last line.
- `test T-0041 tick`: items ticked and logged, the hint for `confirmed` shown once all were ticked. Refused, with the file unchanged: an already ticked item, a number out of range (also beside a valid one), a number given twice, no number. Also refused: a number with `pending`, a ticket not waiting for a test, a ticket held by a working tree.
- `status`: the line about a round appeared with 15 down to 11 waiting tickets and not with 10 or 9.
- `python3 tools/tickets.py check` and `python3 tools/check.py --quick` with this ticket in `review`.

Not verified: how the Markdown of `testplan` looks in a particular viewer. Nothing needs the device.

## Log

- 2026-12-30 wolkstein: draft -> ready. Asked for by the maintainer; written out by the planner
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0062
- 2026-12-30 ticket-builder: in_progress -> review. review key with its check and mark, testplan, test tick, status line; workflow, reviewer, builder and CLAUDE.md updated
- 2026-12-30 wolkstein: finished ticket/T-0062 at 50b0267c1bb2ca1090c22397e2cb4520f7fd069f
- 2026-12-30 planner-fable: review -> done. Reviewed by the planner: diff read, checks run

## Result

Built by ticket-builder, reviewed by the planner on 30 December 2026: the whole diff read; `python3 tools/tickets.py check` and `python3 tools/check.py --quick` run in the working tree, both pass. The commands were tried by the builder in throwaway clones; the planner used `testplan` on the repository right after the merge. Accepted choices of the builder: a ticket whose items are all ticked gets no section in the test plan and is named in its last line; `tick` refuses a ticket that is not `pending` and a number given twice; `CLAUDE.md` carries the independent review only, the rest is in `docs/`; the mark in `list` and `status` shows in state `review`. Left for the template (T-0058): the reviewer agent's template and the session-end skill do not name the new key or the test plan.
