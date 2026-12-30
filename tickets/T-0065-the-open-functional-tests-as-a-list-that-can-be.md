---
id: T-0065
title: The open functional tests as a list that can be ticked on GitHub, and read back
type: feature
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

Idea of the maintainer of 30 December 2026: functional tests are often done at a device that does not stand beside the computer. The list of open tests should be on GitHub in a form that can be ticked in its web interface, on a tablet, and the result should come back into the tickets.

Planner's proposal, to be confirmed: GitHub renders checkboxes that can be ticked with one touch only in issues (and pull requests), not in files of the repository. So: a workflow writes the output of `tools/tickets.py testplan` into one issue ("Functional tests", always the same one, updated at every push; it needs the permission `issues: write` and nothing else). The maintainer ticks there. A command, for example `tools/tickets.py testplan --from-issue`, reads the body of that issue through the public API of GitHub and ticks the same items in the tickets, with a log entry each; the planner or the maintainer commits. Only the owner and collaborators can change the body of an issue, so nobody else can tick. To be thought through when written: each item needs a stable mark in the list (ticket id and item number) so that reading back cannot hit the wrong item; a push in between must not untick what was ticked on GitHub but not yet read back; what is read from the issue is data (only the state of known boxes is taken, and a remark per item if wanted); the template repository is private, where reading needs a token (`gh` or an environment variable) and this repository does not; the list is public here, as the tickets already are.

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] The open functional tests as a list that can be ticked on GitHub, and read back

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

## Result

