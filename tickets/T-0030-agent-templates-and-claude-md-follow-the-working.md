---
id: T-0030
title: Agent templates and CLAUDE.md follow the working tree routine
type: docs
state: done
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [docs/development/builder.md, docs/development/reviewer.md, CLAUDE.md, tools/claude/agents/ticket-builder.md, tools/claude/agents/ticket-builder-small.md, tools/claude/agents/ticket-builder-complex.md, tools/claude/agents/ticket-reviewer.md]
commits: [8598abb]
---

## Goal

Since T-0025 a builder who is given a working tree (`.worktrees/T-nnnn`) commits there, and the reviewer judges `git diff main...ticket/T-nnnn`. The three builder templates in `tools/claude/agents/` still end with a flat "You do not commit", the reviewer template still names only `git status` and `git diff`, and `CLAUDE.md` does not mention `start`, `finish` and working trees. Bring them in line with `docs/development/builder.md` and `reviewer.md`, which are already correct.

## Context

The templates are short and point to the documents for the procedure; keep them that way: say only what differs with a working tree (work and commit only there; never `done`) and refer to builder.md or reviewer.md. In `CLAUDE.md`, the section on planner and builders gets the routine in a few lines: `tools/tickets.py start T-nnnn` before handing a ticket to a builder agent, the agent is told the path of the working tree, review of the branch diff, `finish`, two commits, `finish --cleanup`; working directly in the main checkout stays allowed for a single small ticket. Do not copy the installed files in `.claude/`: they are local and not in the repository; say in your report that they need to be refreshed by hand.

## Scope

The four templates in `tools/claude/agents/` and `CLAUDE.md`. Not the documents in `docs/`, not `tools/tickets.py`, not `.claude/`.

## Acceptance criteria

- [x] Agent templates and CLAUDE.md follow the working tree routine

## Verification

- Read the four templates and `CLAUDE.md` against builder.md and reviewer.md. Builder templates
  (small, standard, complex): "You do not commit" replaced by working-tree commit rule, main
  checkout no commit, never `done`. Reviewer template: working tree reviews
  `git diff main...ticket/T-nnnn` with clean `git status`. CLAUDE.md: new bullet with the
  `start` / `finish` / `finish --cleanup` routine, consistent with workflow.md "Working trees".
  `grep "do not commit\|You do not commit"` over the templates and CLAUDE.md finds nothing.
- Command names checked against `tools/tickets.py` (`cmd_start`, `cmd_finish`, `--cleanup`).
- `python3 tools/tickets.py check`: "30 ticket(s), 2 session(s), 0 problem(s)", exit 0.
- Not verified: the installed copies in `.claude/` are not refreshed (out of scope; they need
  refreshing by hand, e.g. `python3 tools/tickets.py claude-setup`). No functional test applies.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 planner-fable: ready -> in_progress. Branch ticket/T-0030
- 2026-12-28 ticket-builder-small: in_progress -> review. Agent templates and CLAUDE.md follow the working tree routine
- 2026-12-28 planner-fable: finished ticket/T-0030 at 4ab1cd1c06cedf7f54c20ab8927e8c0717470b85
- 2026-12-28 planner-fable: review -> done. Review passed

## Result

Templates and `CLAUDE.md` describe the working tree routine. First ticket built in a working tree, on the Windows drive: `start` took three seconds, the builder committed there, `finish` staged the squash next to another builder's uncommitted files. Reviewed by the planner from `git diff main...ticket/T-0030`.
