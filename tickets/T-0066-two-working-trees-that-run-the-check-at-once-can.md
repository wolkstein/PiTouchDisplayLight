---
id: T-0066
title: Two working trees that run the check at once can test each other's build
type: bug
state: draft
tier: small
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: []
commits: []
---

## Goal

Noticed by the builder of T-0050 on 30 December 2026, not shown by a failure: `tools/check.py` builds and uses Docker images with fixed names (`pi-touch-display-light:dev`, `:build`, `:touch`) in every working tree. Two builders that run it at the same time can overwrite each other's image between build and use, and then check the other's code; with the longer run since T-0050 this is more likely. Until this is solved the planner does not let two tickets that change the app run the check at the same time. Idea: a name that carries the working tree (the ticket id, or a hash of the path), and a clean-up of such images at `finish --cleanup`.

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] Two working trees that run the check at once can test each other's build

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

## Result

