---
id: T-0103
title: Places: the radius button shows that a list is loading
type: feature
state: done
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0099]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/ui_switch.c, pi_touch_display_light/DOCS.md]
commits: [54c326b]
functional_test: confirmed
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

- [x] While the list of the shown category loads, the button shows the bar; with the list, an error or a break-off it is gone; shown with pictures from a run against a slow local server
- [x] The button works while the bar is shown: a tap changes the radius as before
- [x] After a change to a category that does not load there is no bar
- [x] `python3 tools/check.py` and `python3 tools/check.py sanitize` pass

## Verification

Pictures of the button in the three states, and the run that made them.

Done by the builder (ticket-builder). The demo mode cannot hold a category on loading (`demo_fill` answers at once),
so the pictures come from runs of the scripted finger against the slow local server: a copy of the harness of
T-0099 with five new scenarios, kept in `/home/wolke/ptdl-harness/places-t0103/` (pictures `m1.png` to `m3.png`,
single ones under `harness/out/new/`). No real server was contacted.

```
docker build -q --target build -t ptdl-t0103:build pi_touch_display_light
sed 's/^FROM pi-touch-display-light:build/FROM ptdl-t0103:build/' tools/check/touch/Dockerfile | docker build -q -t ptdl-t0103:new -f - tools/check/touch
python3 -B <harness>/run.py $PWD ptdl-t0103:new bar        # bar-tap, bar-cat, bar-error, bar-german
```

All five ended with exit code 0, also with the sanitizer build (`ptdl-t0103:san`), without a report. Looked at:

| Scenario | Seen |
|---|---|
| `bar` | no bar at 10 km; bar within the half second after the tap and while the request runs; gone with the list |
| `bar-tap` | pressed look still shows over the bar; a tap on the button with the bar goes to 50 km (request broken off, new one sent), the next to 2 km: answered from the list, broken off, no bar |
| `bar-cat` | Sights loading: bar; Food (has its list): none; back to Sights: bar again |
| `bar-error` | bar while loading; "Search too large for the map service" and no bar |
| `bar-german` | the bar behind "Umkreis 25 km" |

The label stays readable; chips and button are where they were.

The bar is the button's background in the widget's colour at 30 %, what a switch's full bar looks like. It is no
object of its own, as it never has another width. It is set in `places_status`, in the branch that writes
"Loading places ...", so the two cannot disagree. What follows from that: with no position the status reads
"No position" and there is no bar, even if a request still runs; and a second places widget is redrawn when the
status line is. Neither was run.

**Checks:** `python3 tools/check.py` passes (touch 71 of 71; `WARN rules`: `places.c` 659 lines, unchanged here,
T-0101). `python3 tools/check.py sanitize` passes (17 pictures, 71 of 71).
The shared docker tags were also written by another builder: after the run with the ticket in `review`, the
executables in the `dev`, `check` and `touch` images were compared with builds of this tree under own tags (same).

**Not verified:** the real display, also whether the tint is visible enough there; a real server.

## Functional test

- [x] On the display: tap the radius to a value that has to be fetched: the button shows the bar until the list is there
- [x] Tap again while the bar is shown: the radius changes

## Log

- 2027-01-01 planner-fable: draft written from the maintainer's idea.
- 2027-01-01 planner-fable: planned with the maintainer's decision: the bar, no lock.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0103
- 2027-01-01 ticket-builder: functional test pending -> pending
- 2027-01-01 ticket-builder: in_progress -> review. bar on the radius button while the shown list loads; set in places_status
- 2027-01-01 wolkstein: finished ticket/T-0103 at f4724bc11206356db6d050f9bcd0eca980bdf788
- 2027-01-01 planner-fable: reviewed. Read the change (three lines in `places_status`: the button's
  background is tinted while the status reads "Loading places ..."; no object of its own, since
  the bar never changes its width) and looked at the picture of the four states: tinted during
  the half second and the request, dark before and after, label readable, nothing shifted.
  `python3 tools/check.py` in the working tree: exit 0, touch 71 of 71, `WARN rules` for `places.c`.
  The harness runs were not repeated. For the maintainer to judge on the device: whether the tint
  of 30 % is strong enough. Accepted.
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 1, 2. 0.7.7 on the display: the tint is seen and strong enough; taps while loading changed the radius, the log shows the requests broken off
- 2027-01-01 maintainer: functional test pending -> confirmed

## Result

While the status line reads "Loading places ...", the radius button's background is the widget's
colour at 30 % over the normal background, the look of a switch that waits; the button works all
the time. Shown with a slow local server for loading, an error, a break-off and a change of the
category. With no position there is no bar, as there is no "Loading" text.
