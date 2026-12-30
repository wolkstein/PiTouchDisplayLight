---
id: T-0056
title: After a save that left a widget out, leaving the editor gives no warning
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

Noticed by the builder of T-0055 on 30 December 2026, read in the code and not reproduced: `save()` in `web/editor.html` sets `dirty = false` after every successful save, also when a widget or button without an entity was left out. The unfinished widget is then only in the page; reloading or leaving gives no warning and it is lost. It was so before T-0055; since then the status line at least says what was left out. Proposed: the editor stays "changed" while something is left out. To be checked first: where `dirty` is used (the warning on leaving, the status line), so that the message of T-0055 is not overwritten by "Unsaved changes".

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] After a save that left a widget out, leaving the editor gives no warning

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

- 2026-12-30 planner-fable: From the review of T-0064: the warning after a save that left something out, or changed a hold time, is short-lived as well: the marked field is gone after a reload, and the status line is replaced when the list of entities arrives or Refresh is pressed

## Result

