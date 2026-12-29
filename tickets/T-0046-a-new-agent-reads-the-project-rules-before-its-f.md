---
id: T-0046
title: A new agent reads the project rules before its first answer
type: chore
state: draft
tier: standard
created: 2026-12-29
updated: 2026-12-29
depends: []
context: [docs/PROJECT.md, docs/development/workflow.md, docs/development/builder.md, CLAUDE.md, CONTRIBUTING.md, tools/tickets.py, tools/claude/settings.json, tools/claude/skills/session-start/SKILL.md]
commits: []
---

## Goal

An AI agent that opens this repository for the first time reads the rules before it answers, without the user having to point it there. Contributors other than the maintainer will not know that they have to.

## Context

What happened on 28 December 2026: a planner session (Claude Fable) was opened in the repository, and the first message of the maintainer asked to look at the current tickets. The agent ran `tools/tickets.py status`, reported it, and went on working for hours: it recorded device checks, wrote tickets and evaluated logs. It had read `CLAUDE.md` and parts of `workflow.md`, but not `docs/PROJECT.md`, `builder.md`, `reviewer.md`, `architecture.md`, `decisions.md` or `building.md`. It said so only when the maintainer asked, read the first four then, and the last four only after a second question. In earlier sessions the maintainer had pointed the agent to the rules by hand.

Why it could happen, as the agent that did it sees it (an account, not a measurement):

- `CLAUDE.md` says "Read `docs/PROJECT.md` before anything else" in its introduction, and then, under "Every session", "1. Before anything else, run `python3 tools/tickets.py status`". Two things are first; the one that matched the user's request won.
- The session-start hook prints the status by itself. That looks like the start of the session being done.
- Nothing makes the reading visible. Whether an agent has read the documents cannot be seen from outside unless it says so.
- The cost showed later: a ticket with a rule looser than Home Assistant's, a wrong conclusion in T-0015 that had to be corrected, and decisions that were not checked against `decisions.md` when they were taken.

Not known: whether other models or tools behave the same way; whether a longer `CLAUDE.md` would be read less carefully.

## Scope

To be decided with the maintainer before this becomes ready. Proposals:

1. `CLAUDE.md`: one numbered list for the start of a session, with the reading as step 1 and the status as step 2, and no second "before anything else". Step 1 names the documents for every session (`docs/PROJECT.md`, `docs/development/workflow.md`) and the ones for a role (`architecture.md` and `decisions.md` before writing a ticket that changes code, `builder.md` before building, `reviewer.md` before a review, `building.md` before building or checking).
2. The agent says in its first answer which of these documents it has read in this session. That makes it visible, and a user can see at once when it is missing.
3. `tools/tickets.py status` (and with it the hook) ends with one line that says the same, for a session that has not read them yet.
4. The skill `/session-start` gets the reading as its first step.
5. `CONTRIBUTING.md`: one sentence that an AI agent is expected to state what it has read.

Not in scope: checking mechanically that a file was read (not possible from the repository); rules for tools other than Claude Code beyond what `CONTRIBUTING.md` says.

## Acceptance criteria

- [ ] `CLAUDE.md` has one unambiguous order for the start of a session, with the reading first
- [ ] The status output, the hook and the session-start skill point to the reading
- [ ] A fresh agent session, opened with a first message that asks for something else, reads the documents and says so (tried by the maintainer with a new session)

## Verification

_To be filled in after the work._

## Log

## Result
