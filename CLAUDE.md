# Pi Touch Display Light

A lightweight touch panel for Home Assistant OS that draws directly through DRM/KMS.

The rules are in `docs/`. What to read, and when, is step 1 of "Every session" below.

## Every session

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

The `.claude/` folder is not part of the repository. `python3 tools/tickets.py claude-setup`
installs the project's builder and reviewer agents, the skills `/session-start`,
`/session-end` and `ptdl-dev`, and a hook that shows the status automatically. Offer it once
if they are missing; everything also works without them. `claude-setup --check` changes nothing
and says which of these files are present, missing or different. A guide to the first session:
`docs/development/first-session.md`.

## Planning and building

- The main session is the planner and runs on the most capable model (Fable or Opus). It
  writes tickets and assigns each to the builder agent of its tier
  (`python3 tools/tickets.py next` shows which). If the project agents are not installed, use
  a general agent with the tier's model (small: haiku, standard: sonnet, complex: opus) and
  tell it to read and follow `docs/development/builder.md` for that ticket. The planner builds
  itself only when a ticket is `complex` and no split makes sense, or when the user asks.
- Building in a working tree (the default for an agent; see "Working trees" in
  `docs/development/workflow.md`): `python3 tools/tickets.py start T-nnnn` in the main checkout,
  commit `Start T-nnnn`, then give the builder the working tree path it prints. The builder
  commits in that tree. Review the branch with `git diff main...ticket/T-nnnn`, then `finish`
  stages the squash; commit the change with the ticket in `review`, record the commit under
  `commits:` and `state T-nnnn done`, commit `T-nnnn done`, then `finish T-nnnn --cleanup`. A
  single small ticket may be built directly in the main checkout instead.
- A ticket must be buildable from what it names. Put what you learned in the conversation into
  its Context section; the builder will not see the conversation.
- When a builder reports a problem, solve it together: fix the ticket or the plan. Do not tell
  it to work around the problem.
- You are a builder when you are given a ticket to build. Then
  `docs/development/builder.md` applies to you, above all: stop and report instead of
  improvising.

## Review and debugging are not optional

- Nothing is `done` without a review by someone other than its builder, following
  `docs/development/reviewer.md`: the planner, or a reviewer agent with the planner deciding. This holds for AI-written and for
  human-written changes alike. A ticket whose fault could switch a real load, lose data, send data out of the device or
  lower the security rating gets `review: independent` (in doubt, set it): someone who did not write it reviews it, the planner decides.
- A bug is fixed only after its cause is shown by evidence: a reproduction, a log line, a
  failing check. A change made on a guess is recorded as a guess, and its ticket stays open
  until the effect is confirmed. See "Debugging" in `docs/development/workflow.md`.
- When evidence is missing, the first step is to make the program tell us more (a log line, a
  counter, a check), not to try a fix.

## Rules that are easy to forget

- Everything in the repository is English: code, comments, docs, tickets, commit messages. The
  conversation with the maintainer may be in German.
- A change a user can notice needs a `CHANGELOG.md` line and a version bump in `config.yaml`
  and `ptdl.h`, in the same commit.
- Say what was verified and how, and what was not. Much needs the real display, which you do
  not have: render with `--snapshot`, and name what the maintainer has to try on the device.
- The maintainer pushes; pushing `main` publishes a release. Commit locally, then say so.
- No personal data in the repository: no entity names, locations, addresses or raw logs of a
  private installation. Never send a real position to an internet service in a test; the
  development skill names a neutral test position.
- `python3 tools/check.py` must pass before a ticket goes to review, and is run at a review. It
  builds the app and checks what can be checked without the device, the YAML files and the
  editor's JavaScript included.

## Commands

```
python3 tools/tickets.py status      what is going on
python3 tools/tickets.py next        tickets that can be started, with their agent
python3 tools/tickets.py check       must pass before every commit
python3 tools/check.py               must pass before review, and at a review
```

Building, rendering, checking and debugging: `docs/development/building.md`.
