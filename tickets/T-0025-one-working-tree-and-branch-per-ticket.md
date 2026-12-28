---
id: T-0025
title: One working tree and branch per ticket
type: chore
state: ready
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: [T-0023]
context: [tools/tickets.py, docs/development/workflow.md, docs/development/builder.md, docs/development/reviewer.md]
commits: []
---

## Goal

Builders currently leave their changes uncommitted in the one shared checkout. Only one builder can work at a time, an abandoned ticket leaves debris, and the reviewer sees a mix of changes. Give every ticket its own git working tree and branch.

## Context

Today: `tools/tickets.py state T-nnnn in_progress` in the shared checkout, the builder edits there and does not commit, the planner reviews `git diff`, commits, and moves the ticket to done. The ticket file itself is changed by the builder (state, log, verification), so it has to travel with the branch without conflicting with the main checkout.

Design, decided by the planner:

- `tools/tickets.py start T-nnnn [--who NAME]`, run in the main checkout: requires the ticket to be `ready` with its dependencies finished and its file unmodified in git; sets it to `in_progress`; commits exactly that file with the message `Start T-nnnn`; creates the branch `ticket/T-nnnn` from that commit and a working tree for it in `.worktrees/T-nnnn` (the directory `.worktrees/` is ignored by git); prints the path.
- The builder works only inside that working tree and commits there, as often as useful. Moving the ticket to `review` or `blocked` happens there too and is committed.
- The reviewer looks at `git diff main...ticket/T-nnnn`.
- `tools/tickets.py finish T-nnnn`, run in the main checkout by the planner after an accepted review: squash-merges the branch into the current branch without committing, so that the planner can record result and commits, move the ticket to `done` and make the one commit; prints these next steps. `tools/tickets.py abandon T-nnnn` removes working tree and branch after a confirmation flag `--yes` and is for dropped work.
- After the final commit, `finish --cleanup T-nnnn` (or a second call) removes the working tree and deletes the branch.
- A done ticket's `commits:` names the squash commit on main.
- Small sessions may still work directly in the main checkout: `state ... in_progress` keeps working. The documents say that the working tree is the default as soon as an agent builds, and required when more than one builder works at the same time.

## Scope

The three commands, `.worktrees/` in `.gitignore`, and the documents workflow.md, builder.md and reviewer.md updated to this routine. `status` shows for a ticket in progress whether it has a working tree.

Not in scope: pushing branches, pull requests, running several builders automatically.

## Acceptance criteria

- [ ] `start` creates branch and working tree and leaves the main checkout clean
- [ ] A builder can move the ticket to review inside the working tree and commit it there
- [ ] `finish` brings the changes into the main checkout as one uncommitted change without conflicts in the ticket file
- [ ] The cleanup removes working tree and branch
- [ ] `start` refuses a ticket that is not ready or whose dependencies are open
- [ ] The documents describe the routine for planner, builder and reviewer
- [ ] `python3 tools/tickets.py check` passes

## Verification

Exercise the whole routine in a throwaway copy of the repository (`git clone` of this repository into a scratch directory, then copy your changed files over; a copy without history fails the check, because done tickets name commits): start, change a file and the ticket in the working tree, commit, finish, final commit, cleanup; and the refusals. Do not create working trees in the real repository while testing.

## Log

- 2026-12-28 planner-fable: draft -> ready

## Result

