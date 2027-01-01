---
id: T-0088
title: Places: touches pass through the detail view, and a category can stay on Loading
type: bug
state: done
tier: standard
review: independent
created: 2027-01-01
updated: 2027-01-01
depends: [T-0087]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/places.c, pi_touch_display_light/src/ui.c, pi_touch_display_light/src/ui_common.h, tools/check/touch/cases.json]
commits: [8817641]
functional_test: confirmed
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

- [x] With a detail open, taps on its body and where rows, categories and the radius button lie under it change nothing; "Back" closes it
- [x] The text of a detail can be scrolled by dragging it
- [x] Three categories tapped quickly while the first request runs all end with a list or an error, none on loading; shown with a slow server or said how else
- [x] valgrind finds no invalid write when a detail with a loading article is replaced or closed
- [x] `python3 tools/check.py` passes

## Verification

The touch test with the new cases. For 3, a mock or a scratch server that answers late; say what
was used. For 2, the valgrind run `building.md` describes, on a path that is not the demo's
synchronous one; if that cannot be made, say so.

Done by the builder (ticket-builder). All commands from the working tree.

**Waiting jobs:** every waiting job is kept, with no queue: what waits is whatever is in the loading
state (`cats[]`, `wiki`), and `start_next()` in `places.c` picks it (the article, then the category
asked for last, then the others). Chosen over dropping and resetting: `next_job` and `has_next` go,
there is no old state to restore, and a category tapped in between gets its list without a second
tap. Fault 4 follows from it: `places_check` asks again for another radius while loading, the running
answer no longer matches and is discarded, and the category, still loading, is sent again.

**Sent only while looked at** (decided by the planner, see Log): `start_next()` asks
`ptdl_ui_places_seen()` (new, in `ui_places.c`, declared in `ptdl.h`: the display is on and a places
widget is on the active tab, the condition of `places_check`'s automatic path) when no request is under
way. If not, everything waiting goes back to `PTDL_PL_NONE`: the tick of `places_check` asks for the
shown category again, a tap for any other. An article dropped this way is asked for again by the tick
while its detail is open (`ptdl_places_wiki` treats `NONE` as not asked), or by opening it again. A
request under way runs to its end, its try of the second server included. `DOCS.md` and the header of
`places.c` therefore read as before this ticket.

**Repository checks**

- `python3 tools/check.py`: every step PASS (build, render 17 pictures, budgets, mock test, touch 70
  of 70, YAML, editor script, rules, tickets).
- `python3 tools/test_touch.py --valgrind`: 5 of 5 cases passed.
- The two new cases, `python3 tools/test_touch.py "open detail" "under a detail"`: both PASS. With
  `places.c` and `ui_places.c` of commit 7eed183 both FAIL (the second at `500 gone 25 km`: the tap
  had changed the radius).

**Scratch harness** (outside the repository, may be lost at a reboot):
`/tmp/claude-1000/s/536907438815/scratchpad/places/` with `run.py` and `srv/server.py`. A
`python:3.13-alpine` container with `--network none` serves the map server (`places_server` option),
`de.wikipedia.org` over HTTPS with a throwaway certificate, and `tools/mock_ha.py`; the app runs in
the same network namespace under the scripted finger, with `PTDL_TEST_POSITION=49.41,8.69`. Nothing
can reach the internet. The scripts of the scenarios and their delays are in `run.py`.

Repeat, old code against new (the tag `pi-touch-display-light:build` is shared: build new last):

```
S=/tmp/claude-1000/s/536907438815/scratchpad/places; O=$(mktemp -d)
git archive 7eed183 pi_touch_display_light tools | tar -x -C $O
docker build -q --target build -t pi-touch-display-light:build $O/pi_touch_display_light
docker build -q -t ptdl-t0088:old $O/tools/check/touch
docker build -q --target build -t pi-touch-display-light:build pi_touch_display_light
docker build -q -t ptdl-t0088:new tools/check/touch
python3 $S/run.py $PWD ptdl-t0088:old queue      # also: radius, scroll, replaced [--valgrind]
python3 $S/run.py $PWD ptdl-t0088:new queue
```

| Scenario | Old code | New code |
|---|---|---|
| `queue`: Food, Camping, Culture tapped while Sights runs (4 s), then each looked at | exit 1, `failed at "13400 see Place food"`; the server got 2 requests (sights, culture) | exit 0; 4 requests (sights, culture, food, camping), a list for each |
| `radius`: radius tapped while Sights loads | exit 1; one request (`around 11000 m`) | exit 0; a second request (`around 26000 m`) after the first, its list shown |
| `scroll`: detail with a long article, dragged up and back down | exit 1, the text does not move | exit 0; "Back" scrolls out of view and returns; `out/scroll/before.png` and `after.png` looked at |
| `replaced --valgrind`: a loading article closed by "Back"; then a loading article replaced by a place without one (`PTDL_DEMO_DETAIL=1`, its job waiting behind a slow places request), then answered | exit 99; invalid reads and writes, the first write in `places_wiki_text` (`ui_places.c:182`) on a label freed by `places_open` | exit 0; no valgrind error, no definite leak |

For criterion 1: the body, the rows and the "Supplies" and "Repair" categories under the detail are
tapped in the first new case, the radius in the second. The first row of categories lies under
"Back" itself.

**Not verified:** the real display and finger (see Functional test), the real Overpass and Wikipedia
servers (none was contacted), the path where a thread cannot be started.

**Sent only while looked at** (same harness, `run.py` scenarios `away-tab`, `away-off`, `away-wiki`;
"before" is commit 3ff785c, which sent waiting requests in any case). Server times in seconds.

```
S=/tmp/claude-1000/s/536907438815/scratchpad/places; O=$(mktemp -d)
git archive 3ff785c pi_touch_display_light tools | tar -x -C $O
docker build -q --target build -t pi-touch-display-light:build $O/pi_touch_display_light
docker build -q -t ptdl-t0088:first $O/tools/check/touch
docker build -q --target build -t pi-touch-display-light:build pi_touch_display_light
docker build -q -t ptdl-t0088:new tools/check/touch
for s in away-tab away-off away-wiki; do for v in first new; do python3 $S/run.py $PWD ptdl-t0088:$v $s; done; done
python3 $S/run.py $PWD ptdl-t0088:new queue      # visible throughout
```

- (a) `queue`, widget visible throughout: exit 0, requests at 0.4 (sights), 4.4 (culture), 5.4 (food)
  and 6.4 (camping), a list for each. `radius`, `scroll` and `replaced --valgrind` also still exit 0,
  valgrind without an error or a definite leak.
- (b) `away-tab` and `away-off`: Food and Camping tapped, then the other tab or the display off before
  the first answer (5 s), back after about 12 s. Before: camping at 5.4 and food at 6.4, while away.
  New: nothing after the first request until return; camping (the shown category) at 15.4 (`away-tab`)
  and 14.4 (`away-off`) without a tap; food only when tapped, at 17.5; `gone Loading places` both times.
- `away-wiki`: an article waiting behind a radius request, then the other tab. Before: Wikipedia asked
  at 7.8, while away. New: asked at 15.4, after return, the detail shows the text without a tap.

**Not verified** for this rule: the real display's switching off (the finger's `off` only sets
`ptdl_screen_off`), and a layout with two places widgets.

**Seen on the way, from the code, not tried, not changed** (worth a ticket): with two places widgets,
both details share `pl_item`. If a detail is open in one and a place is opened in the other, the
first one's article is filled from the second one's place when an answer arrives.

## Functional test

- [x] On the display: open the details of a place, tap and drag on the text: it scrolls, nothing else opens, and the radius does not change
- [x] Tap three categories one after the other: each shows its list in the end
- [x] Tap the radius while a category says "Loading places ...": the list that appears is for the new radius
- [x] Tap two categories and change the tab at once, or let the display go off; come back: the shown category gets its list without a tap

## Review

Independent review by the `ticket-reviewer` agent on 2027-01-01, with the ticket and the change and
without the planner's opinion. Verdict: accept. It ran `python3 tools/check.py` (all PASS, touch 70
of 70) and the runs against the slow scratch server, old code against new: `queue`, `radius`,
`scroll` and `replaced --valgrind` fail with the old and pass with the new; the three `away`
runs pass with the new. It found no path on which something loads for ever, nothing new that
blocks the main loop, and no data shared with the worker without the mutex.

Its findings and what the planner decided:

1. Low: an article that waits is still asked for after its detail was closed, because the close
   leaves it on loading. One article title leaves the device unneeded. Not in this ticket: T-0091.
2. Low, older than this ticket: the sentence in `DOCS.md` "only while the widget is visible and the
   display is on" is not strictly true for a request under way: when the first map server does not
   answer, the second one is asked even if the display went off meanwhile. T-0091; to be decided
   there whether the second try is dropped or the sentence says it.
3. Low, older: a radius tapped while the position is missing can show the list of the old radius.
   T-0091.
4. Two places widgets share the place of the open detail. T-0091.
5. The Result was empty: written by the planner below.

The planner read both commits and accepts the ticket.

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0088
- 2027-01-01 ticket-builder: functional test pending -> pending
- 2027-01-01 ticket-builder: in_progress -> review. detail takes its touches; no stale label pointers; waiting places jobs are kept; radius change while loading is sent
- 2027-01-01 ticket-builder: review -> in_progress. planner: a waiting request is only sent while a places widget is looked at
- 2027-01-01 ticket-builder: decided by the planner: the promise in DOCS.md stays ("Requests are made only while the widget is visible and the display is on"). Privacy ranks above getting every tapped list without a second look, so a waiting category or article is started only while a places widget is looked at, and otherwise set back so that the next look asks again.
- 2027-01-01 ticket-builder: in_progress -> review. waiting requests are sent only while a places widget is looked at
- 2027-01-01 wolkstein: finished ticket/T-0088 at 51d0dee51bb14378cf1b14b8654a84d528e7ad7b
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 1. on the device with 0.7.6: passed, the radius stayed as it was after opening details
- 2027-01-01 maintainer: functional test, ticked item(s) 2. on the device with 0.7.6: passed
- 2027-01-01 maintainer: functional test, ticked item(s) 4. on the device with 0.7.6: passed
- 2027-01-01 maintainer: functional test, ticked item(s) 3. 0.7.7: radius tapped on while loading; the log shows three requests broken off and the list of the last radius
- 2027-01-01 maintainer: functional test pending -> confirmed

## Result

The open detail takes every touch and scrolls; replaced and closed details leave no pointer
behind; what waits for the running request is whatever is still loading, so nothing is lost, and
it is sent only while a places widget is looked at, else set back and asked again at the next
look. Shown by two new touch cases, by valgrind, and by runs against a slow local server without
network (harness outside the repository, a copy in `/home/wolke/ptdl-harness/places/`). No case in
the repository covers the waiting rule, because the demo mode never waits. Not tried: the real
servers and the real display.
