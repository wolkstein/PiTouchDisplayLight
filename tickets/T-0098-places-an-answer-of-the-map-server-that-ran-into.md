---
id: T-0098
title: Places: an answer of the map server that ran into its limit is shown as an empty list
type: bug
state: in_progress
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, docs/development/workflow.md, pi_touch_display_light/src/places.c, pi_touch_display_light/DOCS.md]
commits: []
functional_test: pending
---

## Goal

A places request over a large radius can come back as "0 results" although there are places: the
widget then shows an empty list as if nothing were there, and does not ask again for 24 hours.
The list must say that the map service could not answer, and a later tap must ask again.

## Context

- Seen on the maintainer's device on 2027-01-01 with 0.7.6, in the app's log (the lines hold no
  position): the category of sights gave `60 result(s) ... within 10 km` and `60 result(s) ...
  within 2 km`, and a minute later `0 result(s) in category 0 within 50 km`. Sixty places within
  2 km and none within 50 km cannot both be true.
- Suspected cause, from the read of the code (T-0082) and not yet shown: Overpass answers a query
  that ran into its time limit (`[timeout:25]` in the query) or its memory limit with HTTP 200, an
  empty or partial list `elements`, and a field `remark` that starts with `runtime error`. The
  worker in `places.c` counts "HTTP 200 and an `elements` array" as success and never reads
  `remark`. The category then is `PTDL_PL_OK` with `n = 0` and `t = now`; `places_check` in
  `ui_places.c` finds nothing stale for 86400 s, so a tap on the category does not ask again.
- `docs/development/workflow.md`, "Debugging": the cause is shown before the fix. Here that can be
  done without the device: send the query the app builds for sights over 50 km to one of the
  default servers, with the neutral test position of `building.md` (never another), and look at
  the answer. If that position does not run into the limit, say so and stop: then the first step
  is a log line that names `remark`, and the fix waits for it.
- A partial list (some elements and a `remark`) is as wrong as an empty one: it is not the whole
  answer.
- With a second default server the worker already tries the next one after a failure; an answer
  with a `remark` should count as such a failure. T-0095 made a further server depend on the
  widget being shown; that stays.
- Related and not in this ticket (T-0091): the server limits the answer to 400 elements in its own
  order, so with many matches the list is not the nearest.

## Scope

1. Show the cause as described, and write what the answer held into the Verification.
2. An answer with a `remark` that reports a runtime error is a failed try: logged with the text of
   the remark (cut to a sensible length), followed by the next server as for any failure, and in
   the end shown as "Map service not reachable" or a text of its own that says the search was too
   large for the service, whichever is clearer in both languages; say which you chose.
3. A list that was there before stays, as for any failed request.
4. `DOCS.md` where it describes the places widget, if a sentence on large radii helps the user.
5. Version 0.7.7 in the four places and a section 0.7.7 in `CHANGELOG.md` with a line for this.

## Acceptance criteria

- [ ] The cause is shown with an answer of a real server to the neutral test position, or the ticket stopped as the Context says
- [ ] A local server that answers with `elements` empty and a `remark` gives an error on the panel and in the log, not an empty list; shown before and after the change
- [ ] After such an answer a tap on the category asks again
- [ ] `python3 tools/check.py` passes

## Verification

The real answer (its `remark`, not its places), and runs against a local server: the harness of
T-0088 is in `/home/wolke/ptdl-harness/places/`, outside the repository; work on a copy.

## Functional test

- [ ] On the display: sights with a radius of 50 km show a list or a message that the service could not answer, not an empty list

## Log

- 2027-01-01 planner-fable: written from the log of the maintainer's device; the point was in T-0091 as
  a doubt and is now seen.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0098

## Result
