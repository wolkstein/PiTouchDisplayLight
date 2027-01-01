---
id: T-0111
title: A session has a limit: how much belongs into one
type: chore
state: draft
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: []
commits: []
---

## Goal

`docs/development/workflow.md` says when a session ends, so that its plan and its review describe
the same work and a conversation does not grow until it has to be summarized several times.

## Context

- Session S-2027-01-01-1 ran a whole day, touched 34 tickets and put out five versions. Its plan
  covers the first hour; its review says so.
- The maintainer's proposal on 2027-01-01: one session, one ticket.
- The planner's doubt, to be decided with the maintainer before this is written: tickets that go
  out together (T-0083 and T-0084 as one version, or a fix with the ticket that makes its evidence)
  would need a session each, and a small docs ticket would cost more in starting and ending than
  in work. A rule by the subject may fit better: a session holds one ticket, or the tickets of one
  version, and ends at the latest with the push; a ticket written on the way as a draft does not
  count.
- The maintainer's second proposal, which he prefers: a look at the clock instead of a count. After
  about an hour of a session: are its tasks done, that is one to three tickets? If the ticket in
  work still needs three or four steps, the session may grow past the hour; otherwise it is closed
  and a new one begins.
- For this the planner needs a clock it does not have: a model has no sense of time, and waiting
  for a check or for the maintainer does not pass for it. S-2027-01-01-1 lasted about twelve hours
  by the clock, over thirteen by its commits (first 09:34, last 22:46, 126 commits), and the planner could not have said so without
  looking. So the rule must not rest on the planner's feeling: the session file gets the time it
  was opened, and `tools/tickets.py status` (which the hook shows by itself) prints how long the
  session has been open and how many of its tickets are done, with a line that a look at the
  session is due once an hour has passed. The planner then says so to the maintainer and proposes
  to close or to go on.
- A ticket can be written while no session is open (this one was); the rule should say whether
  that is wanted.

## Scope

_What belongs to this ticket, and what explicitly does not._

## Acceptance criteria

- [ ] _An observable result_

## Verification

_How it is checked: commands, what to look at. After the work: what was actually run and what
could not be verified (for example anything that needs the real display)._

## Functional test

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py test T-0111 pending_

## Log

## Result

