---
id: T-0025
title: One working tree and branch per ticket
type: chore
state: done
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: [T-0023]
context: [tools/tickets.py, docs/development/workflow.md, docs/development/builder.md, docs/development/reviewer.md]
commits: [0424f27]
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

Corrections by the planner after the builder's report of 28 December 2026. They replace the
design above where they differ:

- Two commits instead of one, as the repository does today: `finish` stages the squash, the
  planner commits it, then records that commit's id under `commits:`, moves the ticket to
  `done` and commits that as `T-nnnn done`; then `finish --cleanup`. A commit cannot contain
  its own id, and the check that a done ticket names existing commits is not weakened.
- While a working tree exists, the ticket file in it is the truth. `status`, `list`, `next`,
  `show` and the session commands read that file for this ticket and mark the ticket as being
  in a working tree, so that `review` and `blocked` set on the branch are seen from the main
  checkout.
- One place to edit: while the working tree exists, `state`, `log` and `device` run in the
  main checkout for that ticket refuse and print the path of the working tree. The planner,
  too, writes there (for example the answer to a blocker) and commits there.
- `abandon T-nnnn --yes` copies the branch's ticket file into the main checkout, sets
  `in_progress` or `review` back to `ready` (`blocked` stays `blocked`) with a log entry,
  leaves it uncommitted for the planner, and removes working tree and branch.
- `finish` requires that nothing is staged in the main checkout; on a conflict it restores the
  state before (`git reset --merge`) and says which files conflict. `finish --cleanup`
  refuses unless the ticket is `done` and committed in the main checkout and the working tree
  is clean; it may then delete the branch with force, since git regards a squash-merged branch
  as unmerged.
- The documents say that working trees are made from WSL and are to be used from WSL, since
  they store absolute paths.

Second correction, 28 December 2026 (the first one contradicted itself: `done` has to be set
in the main checkout while the working tree still exists). One rule decides who holds the
ticket:

- The ticket file in the working tree is the truth, for reading and for refusing changes in
  the main checkout, only while the ticket in the main checkout says `in_progress`. `start`
  leaves it there. `finish` requires `review` on the branch, so the staged squash brings
  `review` into the main checkout, and from then on the main checkout holds the ticket:
  `done` can be set there and `next` sees it. If the squash is discarded, or `finish` restores
  after a conflict, the main checkout says `in_progress` again and the working tree holds the
  ticket again, without any marker.
- Rework after a review happens in the working tree before the squash is committed (discard
  the staged squash, let the builder continue, `finish` again). After the squash commit it is
  a new ticket. The documents say so.
- `finish` writes `finished ticket/T-nnnn at <sha>` into the ticket's log as part of the
  staged change; `finish --cleanup` refuses when the branch tip is no longer that commit, so
  that work committed on the branch afterwards is not deleted silently.
- `abandon` sets the state directly; the table of transitions stays as it is.

## Scope

The three commands, `.worktrees/` in `.gitignore`, and the documents workflow.md, builder.md and reviewer.md updated to this routine. `status` shows for a ticket in progress whether it has a working tree.

Not in scope: pushing branches, pull requests, running several builders automatically.

## Acceptance criteria

- [x] `start` creates branch and working tree and leaves the main checkout clean
- [x] A builder can move the ticket to review inside the working tree and commit it there
- [x] `finish` brings the changes into the main checkout as one staged change without conflicts in the ticket file
- [x] From the main checkout, `status` shows a ticket that was set to review or blocked in its working tree in that state
- [x] `state`, `log` and `device` refuse in the main checkout while the ticket has a working tree
- [x] `abandon` leaves the ticket in the main checkout with its log and without working tree and branch
- [x] The cleanup removes working tree and branch
- [x] `start` refuses a ticket that is not ready or whose dependencies are open
- [x] The documents describe the routine for planner, builder and reviewer
- [x] `python3 tools/tickets.py check` passes

## Verification

Exercise the whole routine in a throwaway copy of the repository (`git clone` of this repository into a scratch directory, then copy your changed files over; a copy without history fails the check, because done tickets name commits): start, change a file and the ticket in the working tree, commit, finish, final commit, cleanup; and the refusals. Do not create working trees in the real repository while testing.

Run on 28 December 2026, in clones of this repository under the scratch directory (Linux file
system, git 2.43), with the changed files copied over and throwaway quick tickets; scripts that
drive `tools/tickets.py` and check git's state:

- `start`: refused for an uncommitted ticket, an open dependency, a done and an already started
  one; then made branch and tree, `git status` in main empty, one commit `Start T-nnnn`.
- While held: `state`, `log`, `device` refused in main; `status`, `list`, `show`, `session show`
  showed `in_progress`, `blocked` and `review` from the branch with the working tree named.
- `finish`: refused for a ticket not in `review`, uncommitted changes in the tree and something
  staged; a conflict left HEAD, index and unrelated changes as before; after merging the main
  branch into the ticket branch it went through.
- Discarding the squash (`git reset --merge`) gave the ticket back to the tree; rework and a
  second `finish` worked.
- A dependent ticket appeared in `next` and could be started after `T-nnnn done` while the first
  tree still existed.
- `--cleanup`: refused before `done` was committed, after a commit on the branch after `finish`,
  with an untracked file and with a detached commit in the tree; then removed tree and branch.
- `abandon`: showed what would be lost without `--yes`; from `in_progress` with uncommitted
  notes and from `review` with a hand-deleted tree it gave `ready`, from `blocked` it stayed
  `blocked`; the log came back; refused after `finish`.
- A failing pre-commit hook left ticket and index unchanged after `start`.
- `check` reported no problems at the end, also in a fresh clone of the result.

In the real repository only `check`, `status`, `list`, `next` and `show` were run with the new
code. Not verified: working trees on the Windows drive (`/mnt/c`), including how long
`git worktree add` takes there, and the routine with a real builder agent.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 ticket-builder: ready -> in_progress
- 2026-12-28 ticket-builder: in_progress -> blocked. BLOCKED: 'finish' + one final commit cannot work: that commit would have to contain its own id in commits:. Tried in a scratch clone with plain git: done is refused without commits:; recording the id and amending passes locally but check in a fresh clone says 'commit is not in this repository'. Also: status/session show on main do not see review or blocked set in the working tree; a ticket log entry on main while the branch is open makes the squash merge conflict. Need: planner decision. Proposal: two commits as today (squash commit, then 'T-nnnn done' naming it, then finish --cleanup; tried, check passes in a fresh clone); status/list/session read the ticket file from the working tree; while it exists the ticket is changed only there and tickets.py on main refuses to; define what abandon leaves in the ticket on main. No code written.
- 2026-12-28 planner-fable: Decision on the builder's report: the design could not record the id of its own commit, and the main checkout did not see states set on the branch. All four proposals of the builder are accepted and written into Context; acceptance criteria extended.. Still BLOCKED: 'finish' + one final commit cannot work: that commit would have to contain its own id in commits:. Tried in a scratch clone with plain git: done is refused without commits:; recording the id and amending passes locally but check in a fresh clone says 'commit is not in this repository'. Also: status/session show on main do not see review or blocked set in the working tree; a ticket log entry on main while the branch is open makes the squash merge conflict. Need: planner decision. Proposal: two commits as today (squash commit, then 'T-nnnn done' naming it, then finish --cleanup; tried, check passes in a fresh clone); status/list/session read the ticket file from the working tree; while it exists the ticket is changed only there and tickets.py on main refuses to; define what abandon leaves in the ticket on main. No code written.
- 2026-12-28 planner-fable: blocked -> ready. Design corrected
- 2026-12-28 ticket-builder: ready -> in_progress
- 2026-12-28 ticket-builder: in_progress -> blocked. BLOCKED: two corrections exclude each other (my proposals 1 and 3 caused it). 'state' in main refuses while the working tree exists, but the ticket must be moved to done in main before 'finish --cleanup', which removes the working tree and itself requires done. So done can never be set. Need: planner decision. Proposal: the working tree is the truth (reading and refusing) only while the ticket in the main checkout says in_progress; finish requires review on the branch, so its squash brings review into main and main takes over; a reset of the squash hands it back. No code written.
- 2026-12-28 planner-fable: Decision on the second report: the builder's rule is accepted (the working tree holds the ticket only while the main checkout says in_progress), together with the recorded branch tip for cleanup. Written into Context as the second correction.. Still BLOCKED: two corrections exclude each other (my proposals 1 and 3 caused it). 'state' in main refuses while the working tree exists, but the ticket must be moved to done in main before 'finish --cleanup', which removes the working tree and itself requires done. So done can never be set. Need: planner decision. Proposal: the working tree is the truth (reading and refusing) only while the ticket in the main checkout says in_progress; finish requires review on the branch, so its squash brings review into main and main takes over; a reset of the squash hands it back. No code written.
- 2026-12-28 planner-fable: blocked -> ready. Second correction
- 2026-12-28 ticket-builder: ready -> in_progress
- 2026-12-28 ticket-builder: in_progress -> review. start, finish, --cleanup, abandon built; documents updated; routine tried in scratch clones, not on /mnt/c
- 2026-12-28 planner-fable: review -> done. Review passed

## Result

The working tree routine is in the tool and the documents. The planner's design was wrong twice (a commit naming itself; `done` locked out by the working tree) and the builder stopped both times before writing code; its rule decided the matter. Reviewed by the planner: diff read, and the routine run in a clone from `start` to `--cleanup` including the refusals in the main checkout and a check in a fresh clone. Not tried: working trees on the Windows drive. Follow-ups: T-0030 (agent templates still say not to commit); two working trees running `new` pick the same number; the test image tag is shared between builders.
