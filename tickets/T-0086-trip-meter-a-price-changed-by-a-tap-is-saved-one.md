---
id: T-0086
title: Trip meter: a price changed by a tap is saved one tap late
type: bug
state: in_progress
tier: small
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0085]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui_trip.c]
commits: []
functional_test: pending
---

## Goal

A tap on + or - of the trip meter's price changes the price on the panel, but what is written to
`/data/trips.json` is the price before that tap. After a restart of the app or a saved layout the
price is one tap behind, and the cost is worked out with it.

## Context

Found by a read of the code (T-0082) and reproduced there with the scripted finger in demo mode:
a tap on + shows 2.1 ct, after a reload 2.0 ct; two taps show 2.2 ct, after a reload 2.1 ct.

`trip_price` in `ui_trip.c` is registered for `LV_EVENT_SHORT_CLICKED`, `LV_EVENT_LONG_PRESSED_REPEAT`
and `LV_EVENT_RELEASED`. It saves on `RELEASED` and changes the price on `SHORT_CLICKED`. LVGL sends
`RELEASED` before `SHORT_CLICKED`, so the save comes first. A held button is saved rightly, because
its steps come before the release.

## Scope

Save the price after every change of it, and not more often than needed while a button is held.
Add a case to `tools/check/touch/cases.json` that taps the price and looks at it after a reload, if
the test can do that with what it has; if not, say what is missing.

A line under 0.7.6 in `CHANGELOG.md`; no new version (0.7.6 is not released).

## Acceptance criteria

- [ ] After one tap on + and a reload of the layout the panel shows the price the tap made
- [ ] A held button still changes in steps of 1 ct and is saved once at the end
- [ ] `python3 tools/check.py` passes

## Verification

The touch test with the new case, or the same try by hand with the scripted finger; say which.

## Functional test

- [ ] On the display: tap + once on the price, restart the app, the price is the one that was set

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0086

## Result
