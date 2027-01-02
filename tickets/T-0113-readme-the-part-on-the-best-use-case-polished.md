---
id: T-0113
title: README: the part on the best use case, polished
type: docs
state: done
tier: small
review: planner
created: 2027-01-02
updated: 2027-01-02
depends: []
context: [README.md, docs/PROJECT.md]
commits: [939d45f]
---

## Goal

The part "Best Use Case" of the README, which the maintainer wrote (568ed02), reads like the rest of
the README and claims only what the project can show. The maintainer asked for it on 2 January 2027.

## Context

The heading stays: its words are the ones the people it is for search with. Changed against the
maintainer's text: "add-on" is "app", as everywhere; "vibration-proof" and "no 12V/24V converters"
are gone (not shown, and the Raspberry Pi still needs its supply); the display going off names the
measured 6 W and 3 W of `docs/PROJECT.md`; the hold names its limit of 5 seconds; one point is new,
the reason the app exists: no kiosk browser, about 10 MB of RAM. Lines are wrapped as in the rest.

## Scope

Only what the goal says.

## Acceptance criteria

- [x] README: the part on the best use case, polished

## Verification

Read by the planner against `docs/PROJECT.md` and `DOCS.md` for each claim; `tickets.py check`. The
maintainer reads the text: it is his, and the planner wrote the new one.

## Log

- 2027-01-02 planner-fable: draft -> ready
- 2027-01-02 planner-fable: ready -> in_progress
- 2027-01-02 planner-fable: in_progress -> review
- 2027-01-02 wolkstein: review -> done

## Review

By the maintainer on 2027-01-02, whose text it was: he read the old and the new text side by side and
accepted the new one. The heading, which he wrote, stays and carries the words its readers search with.

## Result

The part reads like the rest of the README, claims only what the project can show, and has one more
point: no kiosk browser.
