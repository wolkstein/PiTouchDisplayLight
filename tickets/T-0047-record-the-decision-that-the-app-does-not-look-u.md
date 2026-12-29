---
id: T-0047
title: Record the decision that the app does not look up place names
type: docs
state: done
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: [docs/development/decisions.md]
commits: [0933a6b]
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

- [x] `decisions.md` has the entry D-026 as written above

## Verification

- Inserted the D-026 block from Scope into `docs/development/decisions.md` in section "Privacy and the
  internet", after D-021, one empty line before and after; the text is copied as written.
- Checked before editing: D-021 exists, D-025 is the highest number, D-026 was not present.
- Ran `python3 tools/tickets.py check` (documentation only, as the ticket says), exit 0:
  `47 ticket(s), 5 session(s), 0 problem(s)`.
- Not verified: nothing on the device; this is a documentation change. The reference to `DOCS.md`
  in the entry is copied as written; the file is at `pi_touch_display_light/DOCS.md`, not at the repository root.

## Log

- 2026-12-29 wolkstein: draft -> ready. Text written out by the planner
- 2026-12-29 wolkstein: ready -> in_progress. Branch ticket/T-0047
- 2026-12-29 ticket-builder-small: in_progress -> review. D-026 entry added to decisions.md after D-021, as written in Scope
- 2026-12-29 wolkstein: finished ticket/T-0047 at d8329740740d6c6ceeb82612616abe64565986e3
- 2026-12-29 planner-fable: review -> done. Reviewed by the planner, see Result

## Result

`docs/development/decisions.md` has the entry D-026 after D-021. Review by the planner: the diff is the text of the Scope and nothing else; `python3 tools/tickets.py check` passes. The builder noted that `DOCS.md` lies in `pi_touch_display_light/`; the short name is how D-016 refers to it as well, so it stays.
