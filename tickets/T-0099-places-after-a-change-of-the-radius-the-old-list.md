---
id: T-0099
title: "Places: after a change of the radius the old list stays; defaults off the steps"
type: bug
state: draft
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/places.c, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/DOCS.md]
commits: []
---

## Goal

Reported by the maintainer on 2027-01-01 from the device with 0.7.6:

1. The radius a category starts with is for some categories a value the radius button cannot set
   (3 km, 15 km): once changed, there is no way back to it.
2. After a change of the radius the list often does not change for a long time. Going from 25 km
   to 50 km and then to 2 km, the list still held all the places of 25 km, also those farther than
   2 km.

The list under a radius must belong to that radius, and a change the app can answer from what it
has must show at once.

## Context

- The steps of the button are `steps[] = {2, 5, 10, 25, 50}` in `places_radius` (`ui_places.c`); the
  defaults are `pl_radius[] = {10, 3, 25, 5, 15, 10, 10}`. Each category keeps its own radius; a
  restart of the app goes back to the defaults.
- What the app's log showed for the report (lines without a position): `52 result(s) in category 2
  within 25 km` at 14:55:29, then nothing for 50 km or 2 km, then `14 result(s) ... within 10 km` at
  14:56:10. So the taps were 25 to 50, to 2, to 5, to 10 within 41 seconds.
- Why the list stayed, from the code, not shown by a run: one request runs at a time. The request
  for 50 km is a large one for the map server and ran for most of that time (see T-0098: such a
  request can end at the server's limit). A radius chosen meanwhile waits for it (T-0088), and its
  request is sent only when the running one has ended. Until then the list of the last answer
  stays on the panel. Whether the status line said "Loading places ..." during that time the
  maintainer did not say; the code sets it.
- The app knows the distance of every place in a list. A list that is complete for its radius
  (`truncated` is false) holds everything for every smaller radius: the 52 places of 25 km hold the
  14 of 10 km. No request is needed for that, which also spares the map server and sends the
  position less often.
- A list that is cut ("Nearest 60", `truncated`) is complete only up to the distance of its
  farthest place.
- Related: T-0098 (an answer at the server's limit is shown as empty), and in T-0091 the point
  that the server limits to 400 elements in its own order.
- Follow "Debugging" in `docs/development/workflow.md`: show the waiting with the slow-server
  harness (`/home/wolke/ptdl-harness/places/`, outside the repository; work on a copy) before
  changing anything.

## Scope

To be settled with the maintainer before this becomes ready:

1. The defaults move to steps of the button: 3 km becomes 5, 15 km becomes 10 (decided by the
   maintainer on 2027-01-01).
2. A smaller radius is answered at once from the list that is there when that list is complete
   for it; no request is sent.
3. While a list for another radius loads, the panel does not show places outside the chosen
   radius as if they belonged to it: proposed is to show at once those of the old list that lie
   inside the new radius, with the status "Loading places ...", and to show the new list when it
   arrives.
4. A request that has been overtaken is broken off, so that the one for the shown radius starts at
   once instead of waiting up to 45 s.
5. The status line of a cut list says so that a larger radius cannot show more ("Nearest 60").

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Functional test

_To be written with the plan._

## Log

- 2027-01-01 planner-fable: draft written from the maintainer's report and the app's log.
- 2027-01-01 planner-fable: the maintainer agreed to the defaults 5 km and 10 km.

## Result
