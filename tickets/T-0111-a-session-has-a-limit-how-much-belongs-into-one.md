---
id: T-0111
title: A session has a limit: how much belongs into one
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

