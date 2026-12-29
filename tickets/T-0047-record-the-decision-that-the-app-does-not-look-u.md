---
id: T-0047
title: Record the decision that the app does not look up place names
type: docs
state: in_progress
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: [docs/development/decisions.md]
commits: []
---

## Goal

`docs/development/decisions.md` records the maintainer's decision of 29 December 2026 that the app does not turn a position into a place name. It was taken in T-0040 and T-0043 and is missing from the list of decisions.

## Context

`decisions.md` says that a decision of this weight gets the next number; the highest so far is D-025. Entries are grouped by topic and need not be in numeric order.

## Scope

Only this: in `docs/development/decisions.md`, section "Privacy and the internet", add after the entry D-021 (one empty line before and after):

```
**D-026 The app does not turn a position into a place name; Home Assistant does.**
A weather widget shows the name that an entity of Home Assistant holds, and no name when none is
given. `DOCS.md` describes one way to fill such an entity from OpenStreetMap. Why: the app would
repeat what Home Assistant can do, and a widget that needs no internet would start to contact it
(D-016, rule 1). Two shortcuts were looked at and dropped: the weather entity carries no place
name, and the addresses in the answers of the places widget are those of the listed places, are
often missing, and exist only with that widget. Revisit: if Home Assistant offers the name of its
own location.
```

## Acceptance criteria

- [ ] `decisions.md` has the entry D-026 as written above

## Verification

_To be filled in after the work; `python3 tools/tickets.py check` is enough for this change._

## Log

- 2026-12-29 wolkstein: draft -> ready. Text written out by the planner
- 2026-12-29 wolkstein: ready -> in_progress. Branch ticket/T-0047

## Result
