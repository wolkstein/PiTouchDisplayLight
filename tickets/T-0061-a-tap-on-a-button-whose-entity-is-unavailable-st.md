---
id: T-0061
title: A tap on a button whose entity is unavailable still sends a service call
type: bug
state: draft
tier: small
created: 2026-12-30
updated: 2026-12-30
depends: []
context: []
commits: []
---

## Goal

Noticed while T-0057 was built (30 December 2026), not new with it: a tap, or a completed hold, on a button whose entity is `unavailable` or unknown to Home Assistant still sends the service call, and the button then shows "..." until the wait gives up. To decide with the maintainer whether the button should do nothing in that state (and perhaps show that it cannot act). Argument for leaving it: the panel never assumes a state (D-007), and Home Assistant is the one to refuse. Argument for changing: a call that cannot succeed, and a wait of ten seconds that tells the user nothing.

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] A tap on a button whose entity is unavailable still sends a service call

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

- 2026-12-30 planner-fable: From the reviews of T-0057 and T-0064: an entity that becomes unavailable during a hold cancels it since 0.7.1, but not when the entity is one that is triggered (button, scene, script): there the hold goes on and the call is sent. Decide it together with what a tap on an unavailable entity does

## Result

