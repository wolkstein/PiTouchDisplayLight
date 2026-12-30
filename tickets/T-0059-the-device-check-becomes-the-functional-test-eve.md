---
id: T-0059
title: The device check becomes the functional test, everywhere and in one commit
type: chore
state: done
tier: standard
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/workflow.md, docs/development/builder.md, docs/development/reviewer.md, tools/tickets.py, CLAUDE.md]
commits: [73df125]
---

## Goal

What this project calls the "device check" is renamed to "functional test", in the tool, the documents and every ticket, in one commit that holds nothing else. Decided by the maintainer on 30 December 2026: the maintainer's projects are software, electronics, mechanical designs and firmware, and what is tracked here is in all of them a real test, done to a written instruction, on the thing that was made; "functional test" is the term at the maintainer's work. The template repository (T-0058) will use the new name, and this repository follows it so that the two stay comparable.

## Context

- The device check is tracked beside the state of a ticket: the front matter key `device_check` (`none`, `pending`, `confirmed`), the section `## Device check` with one checklist item per thing to try, the command `tools/tickets.py device T-nnnn pending|confirmed`, `tools/tickets.py list --device`, and the lines of `status`. `docs/development/workflow.md` describes it under "Device check".
- Counted on 30 December 2026: the term occurs in `tools/tickets.py` (about 40 lines), in `docs/PROJECT.md` and three files of `docs/development/`, in 32 tickets and 2 session files. Log entries in tickets also hold lines such as "device check none -> pending", written by the tool.
- A ticket that is being built in a working tree holds its own copy of its file. This ticket must be built while no other ticket is in progress, or that ticket's file is renamed on one side only.
- The words "device" and "on the device" also mean the real display in ordinary sentences ("confirmed on the device", "the device log"). Those stay: only the name of the mechanism changes.

## Scope

1. New names: the section `## Functional test`; the key `functional_test`; the command `python3 tools/tickets.py test T-nnnn pending|confirmed`; `python3 tools/tickets.py list --tests`; in texts "functional test" where the mechanism is meant. `tools/tickets.py` has no alias for the old names, and `check` reports a ticket that still uses `device_check` or `## Device check`, with the new name in the message.
2. A script, kept outside the repository or deleted after use, rewrites all tickets and session files: the key, the heading, the template lines, the command names in texts, and the log lines the tool wrote ("device check none -> pending" becomes "functional test none -> pending"). It must not touch ordinary sentences about the device. Show in Verification the number of files changed and a sample of each kind of replacement, and how you made sure nothing else was hit (for example a diff restricted to lines that do not match the expected patterns, which must be empty).
3. The documents: `docs/development/workflow.md` (the section becomes "Functional test" and says what it is in general: a real test, to a written instruction, on the thing that was made; here that is mostly the real display), `builder.md`, `reviewer.md`, `docs/PROJECT.md`, `CLAUDE.md`, `CONTRIBUTING.md`, `tools/claude/` where they name it.
4. One commit with only this. No change to the app, no changelog line, no version.

Not in scope: the template repository; any other renaming; changing what has to be tried in any ticket.

## Acceptance criteria

- [x] `grep -rniE "device[ _]check|--device|tickets.py device"` over the repository finds nothing (outside `.git`)
- [x] `python3 tools/tickets.py check` passes; `status`, `list --tests` and `test T-nnnn ...` work and show the same tickets as waiting that `list --device` showed before
- [x] A ticket with the old key or heading is reported by `check`
- [x] The diff of tickets and sessions holds only the intended replacements
- [x] `python3 tools/check.py` passes

## Verification

Run on 30 December 2026 in the working tree. Nothing here needs the device.

**How the grep criterion is read.** `git grep -niIE "device[ _]check|--device|tickets.py device"` still finds two things, both of which have to name the old terms: this ticket's own description, and the four lines of `check_ticket` in `tools/tickets.py` that report an old key or heading (Scope 1 and the third criterion ask for that; the old strings are written plainly, not split up to slip past the grep). Nothing else is found. The criterion is ticked under this reading, which is for the planner to confirm.

**Rewriting tickets and sessions.** A script outside the repository replaced a fixed list in every file of `tickets/` except this one, in this order (number of hits):

| Old | New | Hits |
|---|---|---|
| `The "device check" becomes the "functional test"` (T-0058) | `The try on the device becomes the "functional test"` | 1 |
| `(renaming its device check too)` (T-0058) | `(taking over the new name too)` | 1 |
| `device_check` | `functional_test` | 26 |
| `Device checks` / `device checks` | `Functional tests` / `functional tests` | 3 / 7 |
| `Device check` / `device check` | `Functional test` / `functional test` | 50 / 42 |
| `tickets.py device ` | `tickets.py test ` | 4 |
| `list --device` | `list --tests` | 6 |
| `` `device T- `` | `` `test T- `` | 3 |
| `` `device pending` `` | `` `test pending` `` | 1 |
| `` `device` `` (the command) | `` `test` `` | 6 |
| `device command` | `test command` | 1 |

The two sentences of T-0058 describe this renaming; the plain replacement would have left them saying nothing, so they have patterns of their own.

35 files changed (33 tickets, 2 session files), 140 lines removed and 140 added. Samples: `functional_test: pending`; `## Functional test`; `- 2026-12-28 ticket-builder: functional test none -> pending`; `then: tools/tickets.py test T-0033 pending_`; `python3 tools/tickets.py list --tests`.

**Nothing else was hit.** Before the run, none of the files held any of the new terms except T-0058. Applying the patterns in reverse to the new files gives exactly the old files (`HEAD`) for 34 of the 35; the 35th is T-0058, whose word diff was read: its three changes are the two sentences above and the quoted term in "To be generalised". A search for the term broken across two lines found nothing.

**The tool.** `list --device` saved before the change and `list --tests` after it are byte-identical: the same 15 tickets with the same open items. `status` differs only in the heading line of that list ("Waiting for a functional test (what to try: tools/tickets.py list --tests):") and the note about uncommitted files; the 15 tickets and all counts are the same. `tickets.py check`: 61 tickets, 7 sessions, 0 problems.

In a throwaway clone, on T-0010: the old key alone, the old heading alone and both were each reported by `check` with the new name in the message; `test T-0010 confirmed` was refused with unticked items, accepted with all ticked (log line `functional test pending -> confirmed. tried`), and `test T-0010 pending` set it back; `new` writes the `## Functional test` section and passes `check`; `device` and `list --device` are rejected by the argument parser.

`python3 tools/check.py` with the ticket in `review`: all steps pass (build, 17 pictures, budgets, mock test, YAML, editor script, tickets).

**Documents.** `workflow.md`, `builder.md`, `reviewer.md` and `docs/PROJECT.md` changed. `CLAUDE.md`, `CONTRIBUTING.md` and `tools/claude/` do not name the mechanism and are unchanged; their "on the device" sentences are ordinary ones.

**For the merge.** A ticket written in the main checkout from the old template after this branch was made would be reported by `check` once this is merged; its heading then has to be renamed by hand.

## Log

- 2026-12-30 wolkstein: draft -> ready. Order confirmed by the maintainer: after T-0057, before the template
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0059
- 2026-12-30 ticket-builder: in_progress -> review. Renamed to functional test in the tool, four documents and 35 ticket and session files; grep criterion read as described under Verification
- 2026-12-30 wolkstein: finished ticket/T-0059 at 441f190c83f0b0be2dc5cf26ab90caf96b67199c
- 2026-12-30 planner-fable: review -> done. Reviewed by the planner: diff read, checks run, replacements verified

## Result

Built by ticket-builder, reviewed by the planner on 30 December 2026: the diff of `tools/tickets.py` and the documents read in full; `python3 tools/tickets.py check` and `python3 tools/check.py --quick` run in the working tree, all pass; a normalisation of the planner's own (old and new terms mapped to the same token) shows that 34 of the changed ticket and session files differ in nothing but the renamed terms; the other two are this ticket and T-0058, whose two sentences about the renaming were reworded by exact patterns and read by the planner. Accepted reading of the first criterion: the old names remain only in this ticket's description and in the four lines of `check_ticket` that report them. The installed copies in the maintainer's `.claude/` were not looked at; the templates did not change. Not run: the workflows on GitHub.
