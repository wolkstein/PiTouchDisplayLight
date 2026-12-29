---
id: T-0049
title: Log entries of an agent are filed under the agent, not the git user
type: chore
state: draft
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: []
commits: []
---

## Goal

`python3 tools/tickets.py log T-nnnn "..."` without `--who` files the entry under the git user, so the entries of a builder agent appear as the maintainer's; the builder of T-0032 corrected two by hand (29 December 2026). Decide and build one of: `docs/development/builder.md` tells the builder to pass `--who` to `log` as it does for `state`, or the tool asks for it. To be checked first: what `log` and `state` do today when `--who` is missing.

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] Log entries of an agent are filed under the agent, not the git user

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

## Result

