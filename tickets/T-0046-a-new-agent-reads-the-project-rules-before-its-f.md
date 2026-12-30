---
id: T-0046
title: A new agent reads the project rules before its first answer
type: chore
state: done
tier: standard
created: 2026-12-29
updated: 2026-12-29
depends: []
context: [docs/PROJECT.md, docs/development/workflow.md, docs/development/builder.md, CLAUDE.md, CONTRIBUTING.md, tools/tickets.py, tools/claude/skills/session-start/SKILL.md]
commits: [ce5d1fe]
functional_test: confirmed
---

## Goal

An AI agent that opens this repository for the first time reads the rules before it answers, without the user having to point it there. Contributors other than the maintainer will not know that they have to.

## Context

What happened on 28 December 2026: a planner session (Claude Fable) was opened in the repository, and the first message of the maintainer asked to look at the current tickets. The agent ran `tools/tickets.py status`, reported it, and went on working for hours: it recorded functional tests, wrote tickets and evaluated logs. It had read `CLAUDE.md` and parts of `workflow.md`, but not `docs/PROJECT.md`, `builder.md`, `reviewer.md`, `architecture.md`, `decisions.md` or `building.md`. It said so only when the maintainer asked, read the first four then, and the last four only after a second question. In earlier sessions the maintainer had pointed the agent to the rules by hand.

Why it could happen, as the agent that did it sees it (an account, not a measurement):

- `CLAUDE.md` says "Read `docs/PROJECT.md` before anything else" in its introduction, and then, under "Every session", "1. Before anything else, run `python3 tools/tickets.py status`". Two things are first; the one that matched the user's request won.
- The session-start hook prints the status by itself. That looks like the start of the session being done.
- Nothing makes the reading visible. Whether an agent has read the documents cannot be seen from outside unless it says so.
- The cost showed later: a ticket with a rule looser than Home Assistant's, a wrong conclusion in T-0015 that had to be corrected, and decisions that were not checked against `decisions.md` when they were taken.

Not known: whether other models or tools behave the same way; whether a longer `CLAUDE.md` would be read less carefully.

Decided with the maintainer on 29 December 2026: all five proposals are built.

## Scope

1. `CLAUDE.md`. In the introduction replace the paragraph that begins with "**Read `docs/PROJECT.md` before anything else**" by this one:

   ```
   The rules are in `docs/`. What to read, and when, is step 1 of "Every session" below.
   ```

   Replace the numbered list under `## Every session` (its three items; the paragraph about `.claude/` after it stays) by:

   ```
   1. Read before you answer, whatever the first message asks for: `docs/PROJECT.md` (goals, the
      three rules in order of priority, the current state) and `docs/development/workflow.md`
      (tickets, sessions, review, debugging). Say in your first answer which documents you have
      read in this session. Having read them in an earlier session does not count.
      Before you do one of these for the first time in a session, read its documents too, and say so:
      - write or change a ticket that changes code: `docs/development/architecture.md` and
        `docs/development/decisions.md`
      - build a ticket: `docs/development/builder.md` and `docs/development/building.md`
      - review a ticket: `docs/development/reviewer.md`
   2. Run `python3 tools/tickets.py status` and tell the user what it says. If a session was left
      without a review, do that review with the user first.
   3. Plan before building, following "Starting a session" in `docs/development/workflow.md`.
      Every task becomes a ticket; nothing is built without one, however small. An idea that
      comes up on the way becomes a draft ticket.
   4. End by following "Ending a session" there: review, consistent tickets, clean commit. If the
      user is about to leave without it, remind them once.
   ```

2. `tools/tickets.py`, `cmd_status`: print this as the very first line of the output, always:

   ```
   New session? Read docs/PROJECT.md and docs/development/workflow.md before you answer, and say that you did (CLAUDE.md, "Every session").
   ```

3. `docs/development/workflow.md`, "Starting a session": insert a new step 1 and renumber the others (the reference "If it reports" in the following step stays right):

   ```
   1. Read `docs/PROJECT.md` and this file, unless you have in this sitting. An AI agent reads them in
      every session and says in its first answer which documents it has read; `CLAUDE.md` lists
      what else to read before building, reviewing or writing a ticket that changes code.
   ```

4. `tools/claude/skills/session-start/SKILL.md`: replace the body (the text after the front matter) by:

   ```
   First read `docs/PROJECT.md` and `docs/development/workflow.md` completely, unless you have in this
   session, and tell the user which documents you have read. Then follow the section "Starting a
   session" of `docs/development/workflow.md` step by step with the user. Do not skip a step; say
   which one you are at.
   ```

5. `CONTRIBUTING.md`, section "Using Claude Code": add at its end, as a paragraph of its own:

   ```
   Whatever AI tool you use: have it read the three documents named above before it does anything,
   and have it tell you which ones it has read. An agent that starts on the first request without
   them works from guesses, and it will not tell you unless you ask.
   ```

Keep lines within 100 characters where the file does. Not in scope: checking mechanically that a file was read; the installed copies in anybody's `.claude/` (`claude-setup` does not overwrite them; say so in the Result); changelog and version, since the app does not change.

## Acceptance criteria

- [x] `CLAUDE.md` has one order for the start of a session, with the reading first, and no second "before anything else"
- [x] `python3 tools/tickets.py status` prints the line first; `python3 tools/tickets.py check` passes
- [x] `workflow.md`, the session-start skill and `CONTRIBUTING.md` carry the texts above
- [x] `python3 tools/check.py` passes

## Verification

Run in the working tree on 29 December 2026:

- `python3 tools/tickets.py status`: the new line is the first line of the output, and equals the
  text in Scope 2 (compared with `diff`).
- `python3 tools/tickets.py check`: 47 tickets, 0 problems.
- `python3 tools/check.py`: all steps PASS (build, render, budgets, mock test, YAML, editor script,
  tickets).
- A script found the texts of Scope 1, 3, 4 and 5 unchanged in their files. `git diff` was read;
  steps under "Starting a session" are numbered 1 to 7, and "If it reports" still follows the
  step that runs `status`.
- `grep -niE "before anything else" CLAUDE.md` finds nothing.
- Searched the repository for code that reads the output of `status`: only the hook in
  `tools/claude/settings.json`, which passes it through. `tools/check.py` passes with it.

Seen but not changed: `session start` calls `cmd_status`, so there the new line comes after the
"Started S-..." line, not first.

Not verified: whether a fresh agent session does read the documents (see Functional test); the skill
and the hook were not run in an installed `.claude/`.

## Functional test

- [x] The maintainer opens a fresh agent session in the repository with a first message that asks for something else (for example the current tickets): the agent reads the documents and says which ones before or with its first answer.

## Log

- 2026-12-29 planner-fable: functional test none -> pending. A fresh session can only be tried by the maintainer
- 2026-12-29 wolkstein: draft -> ready. Decided with the maintainer; texts written out
- 2026-12-29 wolkstein: ready -> in_progress. Branch ticket/T-0046
- 2026-12-29 ticket-builder: in_progress -> review. rules are read first: CLAUDE.md, status line, workflow.md, session-start skill, CONTRIBUTING.md
- 2026-12-29 wolkstein: finished ticket/T-0046 at 442b344c5077f32c675dc997442c01bbb3525561
- 2026-12-29 planner-fable: review -> done. Reviewed by the planner, see Result; the try with a fresh session waits for the maintainer
- 2026-12-29 wolkstein: Tried by the maintainer on 29 December 2026 on another machine: fresh clone of a test branch at the state of this ticket, no .claude folder there, Claude Code with Fable 5.2, first message asked to look at the tickets. The agent read two files before answering and began its answer by naming docs/PROJECT.md and docs/development/workflow.md as read in this session. Not seen in that answer: the offer of claude-setup that CLAUDE.md asks for when the project agents are missing. One try with one model; other models and tools are not covered
- 2026-12-29 maintainer: functional test pending -> confirmed. First start in a fresh clone, reported by the maintainer

## Result

`CLAUDE.md` has one order for the start of a session: read first and say what was read, then the status, then plan, then end. `tools/tickets.py status` begins with a line that says so, and with it the session-start hook. `docs/development/workflow.md` ("Starting a session"), the session-start skill and `CONTRIBUTING.md` carry the same.

Review by the planner: the diff was read and holds the texts of the Scope and nothing else; `python3 tools/check.py` passed in the working tree; `status` prints the line first. After `session start` the line follows the "Started" line, which is fine.

Copies already installed in anybody's `.claude/` keep the old session-start skill, because `claude-setup` does not overwrite them: delete the installed `.claude/skills/session-start/SKILL.md` and run `claude-setup` again.

Not verified, and the point of the ticket: that a fresh agent session reads the documents and says so. Only the maintainer can try that, see Functional test.
