---
id: T-0054
title: The power bank widget shows nothing on the device
type: bug
state: draft
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: []
commits: []
---

## Goal

Reported by the maintainer on 29 December 2026 with version 0.6.0 on the device: an `aferiy_p280` widget was added in the editor on a new tab; on the display nothing was shown for it (black), and the app log holds no error. Find the cause by evidence and fix it.

Known: the check renders the widget with demo data and with the mock Home Assistant (T-0039). Not known, to be collected first, nothing of it is a finding yet: whether the new tab itself appeared and only the card is missing, or the tab is missing too; what the stored layout holds for the widget (type, entity, tab), without the names of the installation going into this ticket; whether the chosen entity ends in `_battery` (any other should give the orange hint, not an empty page); the log lines of the start after saving; whether other widgets on that tab would show. The editor was run only in jsdom before the release, never in a real browser, so the path from the editor to the stored layout is the least tried part.

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] The power bank widget shows nothing on the device

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

## Result

