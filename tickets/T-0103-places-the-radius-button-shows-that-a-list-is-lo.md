---
id: T-0103
title: Places: the radius button shows that a list is loading
type: feature
state: draft
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0099]
context: []
commits: []
---

## Goal

The maintainer's idea of 2027-01-01: the radius button itself shows that the list for its radius
is loading, with a bar in its background as the switches have while they wait for Home Assistant,
and cannot be used while it loads.

## Context

- The switch widgets show a bar in the background while a command waits for its answer; the same
  look on the radius button would say where the waiting belongs. Today only the status line says
  "Loading places ...".
- Against locking the button, to be weighed with the maintainer: since T-0099 a tap on the button
  is the way out of a long request (50 km can run for 25 s and more and then fail as too large);
  a running request that is no longer needed is broken off, and a radius the kept list covers is
  answered at once. A locked button would hold the user on the radius that takes longest. Ways
  between: the bar without a lock; a lock only for the half second before the request goes out;
  a lock that a second tap breaks.
- How long a request takes is not known in advance, so the bar cannot show real progress: a bar
  that runs for the time limit of the request, or one that moves without an end, as the switches
  do it (look at `ui_switch.c` or where that bar is drawn).

## Scope

To be settled with the maintainer.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Log

- 2027-01-01 planner-fable: draft written from the maintainer's idea.

## Result
