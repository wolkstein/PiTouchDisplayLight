---
id: T-0103
title: Places: the radius button shows that a list is loading
type: feature
state: in_progress
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0099]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/ui_switch.c, pi_touch_display_light/DOCS.md]
commits: []
functional_test: pending
---

## Goal

The radius button of the places widget shows that the list for its radius is loading: a bar in
its background, as the switches show it while they wait for Home Assistant. The button stays
usable all the time.

## Context

- The maintainer's idea of 2027-01-01 was a bar and a button that cannot be used while it loads.
  Decided the same day: the bar without the lock. Since T-0099 a tap on the button is the way out
  of a long request (50 km can run for 25 s and then fail as too large): a request no longer
  needed is broken off and a radius the kept list covers is answered at once; a locked button
  would hold the user on the radius that takes longest.
- How the switches do it: `ui_switch.c` has a `bar` behind the label that is full while the answer
  is awaited and goes when it has come (`pending`). It does not move: the length of a request is
  not known in advance, and the project avoids animations that run without a finger (see the
  comment above the hold handling there). Take the same look: same colour, same radius of the
  corners, behind the label.
- The button is built in `ui_places.c` near `places_radius`; its label is `u->radius` ("Radius\n10
  km"). The status line already says "Loading places ..." from `places_status`; the bar follows
  the same condition (the shown category is `PTDL_PL_LOADING`, or its request waits the half second
  of T-0099 after a tap on the button) and goes with the list, an error or a break-off.
- The bar belongs to the shown category: after a change of the category it shows that one's state.
- The status line keeps its text; the bar is an addition.
- Goes out with 0.7.7 if that is not pushed yet, otherwise with the next version.

## Scope

1. The bar on the radius button as described.
2. A picture: a case of the renders or of the scripted finger in which the bar is seen, if the
   demo mode can hold a category on loading; say so if it cannot, and show it with the slow local
   server instead (`/home/wolke/ptdl-harness/places-t0099-built/`, outside the repository; work on
   a copy).
3. A line in `CHANGELOG.md`; `DOCS.md` if it describes the button.

## Acceptance criteria

- [ ] While the list of the shown category loads, the button shows the bar; with the list, an error or a break-off it is gone; shown with pictures from a run against a slow local server
- [ ] The button works while the bar is shown: a tap changes the radius as before
- [ ] After a change to a category that does not load there is no bar
- [ ] `python3 tools/check.py` and `python3 tools/check.py sanitize` pass

## Verification

Pictures of the button in the three states, and the run that made them.

## Functional test

- [ ] On the display: tap the radius to a value that has to be fetched: the button shows the bar until the list is there
- [ ] Tap again while the bar is shown: the radius changes

## Log

- 2027-01-01 planner-fable: draft written from the maintainer's idea.
- 2027-01-01 planner-fable: planned with the maintainer's decision: the bar, no lock.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0103

## Result
