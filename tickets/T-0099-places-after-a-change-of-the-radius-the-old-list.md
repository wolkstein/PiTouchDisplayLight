---
id: T-0099
title: Places: after a change of the radius the old list stays; defaults off the steps
type: bug
state: in_progress
tier: standard
review: independent
created: 2027-01-01
updated: 2027-01-01
depends: [T-0098]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/places.c, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/DOCS.md]
commits: []
functional_test: pending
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

1. The defaults move to steps of the button: 3 km becomes 5, 15 km becomes 10 (decided by the
   maintainer on 2027-01-01).
2. The app keeps for a category the list it fetched and up to which distance that list is
   complete: the radius asked for when nothing was cut; the distance of the farthest place kept
   when only the limit of 60 cut it; nothing when the server's own limit was reached (then the
   kept places are not known to be the nearest). A radius chosen on the button that lies inside
   that distance is answered at once from the kept list, filtered by distance, and no request is
   sent; that holds for going down and for going up again. The other reasons to ask again stay
   (moved, older than a day, an error).
3. While a list for the chosen radius loads, the panel shows those places of the kept list that
   lie inside the chosen radius, with the status "Loading places ...", never places outside it.
4. A request that has been overtaken (another radius or position for its category) is broken off,
   so that the one for the shown radius starts at once. The worker must not read the state of the
   UI: the main loop tells it under `wk.mu`, and libcurl's transfer callback ends the transfer. A
   request is not broken off because the widget is no longer shown; that stays as `DOCS.md` says
   (T-0095).
5. The status of a list cut to 60 says how far it reaches, for example "Nearest 60, up to 1.8 km",
   so that it is plain why a larger radius shows the same places.
6. `DOCS.md` where it describes the radius and the requests, if a sentence changes. Lines under
   0.7.7 in `CHANGELOG.md` (T-0098 opens that version); no new version.
7. A case of the scripted finger for what the demo mode can show (a smaller radius shows fewer
   places at once); say what it cannot show.

## Acceptance criteria

- [ ] The waiting the maintainer saw is shown with a slow server before the change: after 25, 50 and 2 km the list of 25 km stays until the request for 50 km has ended
- [ ] After the change the same taps show at once only places within 2 km, and the server receives no request for 2 km when the list of 25 km was complete
- [ ] Going from a complete list to a smaller radius and back sends no request; a radius beyond what the list covers sends one, and until its answer the panel shows no place outside the chosen radius
- [ ] A request overtaken by another radius is ended within a second and the next one starts; shown with the server's log
- [ ] A list cut to 60 says up to which distance it reaches; a list at the server's limit is not used for a smaller radius without a request
- [ ] No category stays on loading; valgrind or the sanitizer mode finds nothing in these runs
- [ ] `python3 tools/check.py` and `python3 tools/check.py sanitize` pass

## Verification

Runs against the slow local server (a copy of the harness of T-0088 or T-0095 in the scratchpad),
before and after, each with the requests the server received and what the panel showed. Say also
what the status line shows while a radius waits behind a running request before the change: the
maintainer could not say whether it read "Loading places ...".

## Functional test

- [ ] On the display: a category with fewer than 60 places at 25 km: tap the radius to 50 and on to 2: at once only places within 2 km are listed
- [ ] Tap on to 5 and 10 km: the list grows at once, without "Loading places ..."
- [ ] A category that starts at 5 km or 10 km: the button comes back to that value after going round all steps
- [ ] In a dense place the status reads "Nearest 60, up to ..." and a larger radius shows the same places

## Log

- 2027-01-01 planner-fable: draft written from the maintainer's report and the app's log.
- 2027-01-01 planner-fable: the maintainer agreed to the defaults 5 km and 10 km.
- 2027-01-01 planner-fable: planned. Independent review, because it changes when the position is sent.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0099

## Result
