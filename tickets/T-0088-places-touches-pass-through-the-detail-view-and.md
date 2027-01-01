---
id: T-0088
title: Places: touches pass through the detail view, and a category can stay on Loading
type: bug
state: in_progress
tier: standard
review: independent
created: 2027-01-01
updated: 2027-01-01
depends: [T-0087]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/places.c, pi_touch_display_light/src/ui.c, pi_touch_display_light/src/ui_common.h, tools/check/touch/cases.json]
commits: []
functional_test: pending
---

## Goal

Three faults of the places widget, found by a read of the code (T-0082):

1. While the details of a place are open, a touch anywhere but on "Back" reaches what lies under
   them: a row of the list (another place opens), a category, or the radius button. Outside the
   demo mode a hidden tap on a category or the radius sends a request to the map server that the
   user did not ask for.
2. Through 1 the app can write to labels that no longer exist.
3. A category, or the Wikipedia text of a place, can stay on "Loading ..." until the app restarts.

## Context

- 1, reproduced with the scripted finger in demo mode: the detail is made with `box()` of `ui.c`,
  which removes `LV_OBJ_FLAG_CLICKABLE`; `places_open` in `ui_places.c` adds only `SCROLLABLE`. An
  object that is not clickable fails LVGL's hit test, so the search goes on to the objects under
  it. Seen: a tap on the body of the detail replaced it by the place of the row underneath; a tap
  where the radius button lies changed the radius from 10 to 25 km. A drag on the text then also
  scrolls what is underneath instead of the detail (from the code, not tried).
- 2, traced: `places_open` deletes an existing detail (`lv_obj_delete(u->detail)`) without clearing
  `u->wiki` and `u->wiki_by`; it sets them again only for a place with an article. Only
  `places_close` clears them. If a detail with a loading article is replaced by a place without
  one and the answer arrives, `places_wiki_text` passes its guard and sets the text of two freed
  labels. Today this is reached through fault 1 (and through `PTDL_DEMO_DETAIL`).
- 3, traced: `ptdl_places_request` in `places.c` sets the category to `PTDL_PL_LOADING` and calls
  `start()`. While the worker is busy, `start()` keeps one waiting job in `next_job` and a newer one
  overwrites it. The overwritten job never runs and nothing sets its category back. `places_check`
  in `ui_places.c` returns at once for a loading category, for a tap too; `cats[]` is static and
  survives a reload of the layout. To get there: a request is under way (up to 45 s per server),
  tap a second category, then a third. The same holds for a waiting Wikipedia job, and a Wikipedia
  job can overwrite a waiting places job.
- Seen on the way: a change of the radius while that category loads sends no request; the answer
  for the old radius is then shown under the new one for up to ten minutes.
- The position is sent rounded; nothing of that changes here.

## Scope

1. The open detail takes every touch on it, and a drag on it scrolls the detail.
2. No pointer to a deleted label is kept, whatever replaces or closes a detail.
3. No category and no article stays on loading for a job that will not run: every job that is
   dropped sets its state back so that the next tap or tick asks again; or every waiting job is
   kept. Choose the simpler one and say why. One request at a time stays.
4. A change of the radius while its category loads leads to a request for the new radius once the
   running one has ended.
5. Cases in `tools/check/touch/cases.json`: a tap on the body of an open detail changes nothing; a
   tap where the radius button lies under it changes nothing.
6. A line under 0.7.6 in `CHANGELOG.md`; no new version.

## Acceptance criteria

- [ ] With a detail open, taps on its body and where rows, categories and the radius button lie under it change nothing; "Back" closes it
- [ ] The text of a detail can be scrolled by dragging it
- [ ] Three categories tapped quickly while the first request runs all end with a list or an error, none on loading; shown with a slow server or said how else
- [ ] valgrind finds no invalid write when a detail with a loading article is replaced or closed
- [ ] `python3 tools/check.py` passes

## Verification

The touch test with the new cases. For 3, a mock or a scratch server that answers late; say what
was used. For 2, the valgrind run `building.md` describes, on a path that is not the demo's
synchronous one; if that cannot be made, say so.

## Functional test

- [ ] On the display: open the details of a place, tap and drag on the text: it scrolls, nothing else opens, and the radius does not change
- [ ] Tap three categories one after the other: each shows its list in the end

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0088

## Result
