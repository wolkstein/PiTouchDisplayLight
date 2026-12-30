---
id: T-0059
title: The device check becomes the functional test, everywhere and in one commit
type: chore
state: in_progress
tier: standard
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/workflow.md, docs/development/builder.md, docs/development/reviewer.md, tools/tickets.py, CLAUDE.md]
commits: []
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

- [ ] `grep -rniE "device[ _]check|--device|tickets.py device"` over the repository finds nothing (outside `.git`)
- [ ] `python3 tools/tickets.py check` passes; `status`, `list --tests` and `test T-nnnn ...` work and show the same tickets as waiting that `list --device` showed before
- [ ] A ticket with the old key or heading is reported by `check`
- [ ] The diff of tickets and sessions holds only the intended replacements
- [ ] `python3 tools/check.py` passes

## Verification

_To be filled in after the work._

## Log

- 2026-12-30 wolkstein: draft -> ready. Order confirmed by the maintainer: after T-0057, before the template
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0059

## Result

