---
id: T-0052
title: Show the widgets in the README with rendered pictures
type: docs
state: draft
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: []
commits: []
---

## Goal

Idea of the maintainer of 29 December 2026: `README.md` shows what the panel looks like, with pictures the app renders itself (`--snapshot` with demo data, as `python3 tools/check.py render` writes them), so that no picture holds anything of a private installation and every picture can be made again from the code. Proposed by the planner: four to six pictures (weather, controls, energy, places, the power bank widget), scaled down, in a folder outside `pi_touch_display_light/` such as `docs/images/` so that they do not get into the image and its size limit; and one command that writes them anew. To be decided when written: which pictures, their size, and whether a check warns when they differ from what the code renders now.

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] Show the widgets in the README with rendered pictures

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

## Result

