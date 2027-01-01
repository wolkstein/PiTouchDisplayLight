---
id: T-0086
title: Trip meter: a price changed by a tap is saved one tap late
type: bug
state: done
tier: small
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0085]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui_trip.c]
commits: [e60cd2a]
functional_test: confirmed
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

- [x] After one tap on + and a reload of the layout the panel shows the price the tap made
- [x] A held button still changes in steps of 1 ct and is saved once at the end
- [x] `python3 tools/check.py` passes

## Verification

Touch test, in `tools/check/touch/cases.json`, with the app built from this change:

- New case "trip meter: a tap on the price is kept by a reload": taps + to 2.1 ct, reloads the layout,
  expects 2.1 ct; two more taps and reloads, expects 2.2 ct, then a tap on - and a reload, expects 2.1 ct.
  Run against the code before the change it fails (`python3 tools/check.py touch "kept by a reload"`:
  the app ends with the script stopped at `500 see 2.1 ct`, the panel showing 2.0 ct after the reload).
  With the change it passes.
- New case "trip meter: a held price is kept by a reload": holds - for 1.5 s, the price reaches 0.0 ct,
  is released, reloaded, and shows 0.0 ct. Passes with the change.
- `python3 tools/check.py touch "trip"`: all six trip meter cases pass (6 of 6).

Not verified by the touch test: that the file `/data/trips.json` itself holds the price. The test reads
the panel after a reload, which rebuilds the widget from the price kept by the save; it does not read the
file. Not observed: the step size of a hold (1 ct) and that a hold writes the file only once. The
maintainer check below covers the file after a restart on the device.

## Functional test

- [x] On the display: tap + once on the price, restart the app, the price is the one that was set

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0086
- 2027-01-01 builder-small: in_progress -> review. Save the price after each tap; touch cases for reload after a tap and after a hold
- 2027-01-01 wolkstein: finished ticket/T-0086 at 7ab2ce397d64f5596536b90d575fdfbc561a9ec6
- 2027-01-01 planner-fable: reviewed. The change is one line: `trip_price` saves after a change by a
  tap. The path of a held button is untouched (steps on `LONG_PRESSED_REPEAT`, one save on
  `RELEASED`), which is why the second criterion is ticked by reading; the new case shows that a
  held price survives a reload. `python3 tools/check.py` in the working tree: all nine steps PASS,
  touch 68 of 68. Accepted. A tap now saves twice (on release and after the change): harmless,
  left. Noted by the builder and left: a hold that is still running when the display goes off
  is not saved on its release.
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 1. on the device with 0.7.6: price changed with +, app restarted at once, price kept; tried twice
- 2027-01-01 wolkstein: functional test pending -> confirmed

## Result

A price set by a tap is saved right after the change. Shown by the touch test: the new case
failed before the change (2.0 ct after the reload) and passes after it. The test looks at the
panel after a reload, not at the file; the restart is the maintainer's functional test.
