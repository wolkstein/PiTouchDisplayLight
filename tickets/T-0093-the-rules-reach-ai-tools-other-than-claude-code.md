---
id: T-0093
title: The rules reach AI tools other than Claude Code: an AGENTS.md and a note for contributors
type: docs
state: draft
tier: small
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: []
commits: []
---

## Goal

A contributor who works with another AI tool than Claude Code (GitHub Copilot's agent, Cursor,
Codex and others) gets the same rules without being told to look for them. Today only `CLAUDE.md`
says "read the documents first, every task is a ticket", and only Claude Code reads that file by
itself.

## Context

- The maintainer tried the workflow on 2027-01-01 with the agent of GitHub Copilot. Seen: at the
  first call the agent wanted to change files, before it had read any rule; told to read the
  rules, it read `docs/` in the prescribed order, ran `tickets.py status`, and described the
  workflow rightly. So the rules themselves can be followed by another tool; what is missing is
  that the tool meets them by itself. One try, with one tool; what the agent said about itself is
  not evidence, what it did is.
- Most tools read a file `AGENTS.md` in the root of the repository; GitHub Copilot also reads
  `.github/copilot-instructions.md`. To be checked against each tool's documentation when this is
  planned, not taken from memory.
- The rules must stand once. Two files that say the same drift apart.
- The hooks, skills and agents of `.claude/` have no counterpart in other tools; there the rules
  hold only as far as the model follows the text. That is to be said plainly.
- The maintainer's thought: `tools/claude/` (agents, skills) can be read by any tool, so `AGENTS.md`
  could tell other tools to read it at the start. To be weighed with the plan: those files are
  short and mostly point to `docs/development/`; what they add is the split into roles (planner,
  builder per tier, reviewer) and the steps of starting and ending a session. Naming the roles
  and their documents directly in `AGENTS.md` may do the same with less reading.
- Decided by the maintainer on 2027-01-01: the workflow in Claude Code has priority and loses
  nothing by this. Other tools are served as far as that costs Claude Code nothing: no rule is
  weakened, no hook, skill or agent is dropped or made more general for their sake. If
  `CLAUDE.md` pointing to `AGENTS.md` turns out to work less reliably in Claude Code than today,
  the rules stay in `CLAUDE.md` and `AGENTS.md` points there.

## Scope

To be written with the plan. The maintainer prefers: the rules stand in `AGENTS.md`, and
`CLAUDE.md` only points to it, if Claude Code then still loads them by itself (its import line
`@AGENTS.md`; to be checked against its documentation and tried in a fresh session); a short part in `CONTRIBUTING.md` and in
`docs/development/first-session.md` for other tools, with the sentence to start a session with.
The same change belongs into the template repository.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Functional test

_None yet._

## Log

- 2027-01-01 planner-fable: draft written from the maintainer's try with another tool.
- 2027-01-01 planner-fable: the maintainer prefers `CLAUDE.md` pointing to `AGENTS.md`.
- 2027-01-01 planner-fable: the maintainer decided that nothing is given up in the Claude Code workflow.

## Result
