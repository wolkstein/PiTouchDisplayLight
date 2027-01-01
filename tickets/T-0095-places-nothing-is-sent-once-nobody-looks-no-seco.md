---
id: T-0095
title: Places: nothing is sent once the widget is not shown (second map server, closed detail)
type: bug
state: in_progress
tier: standard
review: independent
created: 2027-01-01
updated: 2027-01-01
depends: [T-0089]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/places.c, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/DOCS.md]
commits: []
---

## Goal

`DOCS.md` promises for the places widget: "Requests are made only while the widget is visible and
the display is on". Two paths break that, both found by the independent review of T-0088:

1. A request to the map server that is under way tries the second default server when the first
   does not answer, even if the display went off or the tab was changed meanwhile. The rounded
   position then leaves the device while the widget is not shown.
2. The article of a place that waits for the running request is still asked for after its detail
   was closed. An article title leaves the device for nothing, and a waiting category is held up
   behind it (up to 45 s if Wikipedia does not answer).

## Context

- 1, from the code: the worker in `places.c` loops over the servers
  (`for(int i = 0; i < ns && !ok; i++)`, each try with a timeout of 45 s). With `places_server` set
  there is one server and no second try. The worker is a thread of its own and must not read the
  state of the UI: `ptdl_ui_places_seen()` (since T-0088, in `ui_places.c`) belongs to the main
  loop. What the worker may read is what stands under its mutex `wk.mu`. `ptdl_places_poll` runs in
  the main loop on every pass.
- 2, reproduced by the reviewer with the slow-server harness: tap the radius (answer after 5 s),
  open a place with an article, tap "Back" before the map answers; the article was then asked for.
  `places_close` in `ui_places.c` leaves `wiki.state` of `places.c` on loading, and `start_next()`
  sends what is loading, the article first.
- Since T-0088, `start_next()` sends nothing while no places widget is shown and sets what
  waits back to `PTDL_PL_NONE`. A request that is already under way runs to its end; that stays.
- The harness with a slow map server and a local Wikipedia, without network, is outside the
  repository: `/home/wolke/ptdl-harness/places/` (`run.py`, `srv/server.py`); the Verification of
  T-0088 says how it is run. The neutral test position is the one `building.md` names.

## Scope

Wording, asked for by the maintainer: "shown" means that the widget's tab is the open one and the
display is on. Texts for users (`DOCS.md`, `CHANGELOG.md`) say it in those words and never "looked
at" or "look away": the app knows nothing of anybody's eyes, and the words would suggest it does.

1. The worker does not start a try with a further server when, at that moment, no places widget is
   shown. The request then ends as not done: its category goes back to "not asked yet", so that
   it is asked again as soon as the widget is shown, and no error is shown for it. The first try is not broken off.
2. When a detail is closed, an article that only waits is no longer asked for. One that is under
   way runs to its end, and its text is kept for the next opening as today.
3. `DOCS.md`: the sentence stays; add what remains true in spite of it, in one sentence: a request
   that is under way when the display goes off or another tab is opened is finished.
4. A line under 0.7.6 in `CHANGELOG.md` if 0.7.6 is not released when this is built; otherwise the
   next version in the four places.

## Acceptance criteria

- [ ] With the first of two servers not answering and the tab changed (or the display off) before its timeout, the second server receives nothing; after coming back the category is asked for again by itself and shows its list
- [ ] With the widget shown all the time, the second server is still asked when the first fails
- [ ] An article that waited when its detail was closed is not requested; opening the place again asks for it
- [ ] Nothing stays on loading in any of these
- [ ] `python3 tools/check.py` passes

## Verification

Runs with the harness against two local map servers, the first of which does not answer (the
harness may need that added, in a copy in the scratchpad), before and after the change, with the
requests each server received. Say what was run and how to repeat it.

## Functional test

_None: the paths need a map server that does not answer._

## Log

- 2027-01-01 planner-fable: written from findings 1 and 2 of the independent review of T-0088, taken
  out of T-0091 because they touch a promise on privacy.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 planner-fable: wording changed on the maintainer's remark: "shown" (tab open, display
  on) in place of "looked at".
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0095

## Result
