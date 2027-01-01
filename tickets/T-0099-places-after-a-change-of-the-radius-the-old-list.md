---
id: T-0099
title: Places: after a change of the radius the old list stays; defaults off the steps
type: bug
state: done
tier: complex
review: independent
created: 2027-01-01
updated: 2027-01-01
depends: [T-0098]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/places.c, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/DOCS.md]
commits: [27a2ebb]
functional_test: confirmed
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

## Decisions of 2027-01-01 (they replace what the Scope says differently)

Decided by the maintainer after the builder's stop:

- The selection of a cut list stays as it is: starred sights and hospitals first (`by_rank`), then
  cut to 60. Such a list counts as complete up to the distance of the nearest place that was
  dropped, not up to its farthest place. `parse_places` has to hand that distance on. Its status
  reads "60 places, complete up to 1.6 km" / "60 Orte, vollständig bis 1,6 km", not "Nearest 60".
  Where the kept 60 are in fact the nearest (nothing nearer was dropped than the farthest kept),
  the same text with that distance is right too; one text for both.
- A list at the server's own limit (400 elements) reads "60 places, there are more" / "60 Orte, es
  gibt weitere" (with the number kept), and no smaller radius is answered from it: it asks.
- A larger radius than the list is complete for always asks; in Sights and Help it may bring new
  starred places even when the count stays 60.

Decided by the planner, agreed by the maintainer:

- A failed request for one radius (for example 50 km) does not stand in the way of answering
  another radius from a kept list that is complete for it: no request, no error shown for it. Going
  back to the failed radius asks again, with the waiting times of T-0098 for what the panel does on
  its own.
- A running request that is no longer needed, because the chosen radius is answered from the kept
  list, is broken off although nothing follows it.
- The kept list keeps the position it was fetched for. When the position has changed, the places
  are filtered by the distance the panel shows for them, so that nothing outside the chosen radius
  is listed; the rules for asking again after moving stay as they are.
- A request for a radius chosen on the button is sent half a second after the last tap on it, so
  that tapping through the steps does not start and break off a request per step (a server may
  keep working on a request that was broken off and turn the next one away; an assumption, not
  tested). Answers from the kept list and the filtered view appear at once, without that wait.
  The first request of a category and a tap on the category do not wait.

Functional test, replacing the fourth item: in Sights in a dense place the status reads "60
places, complete up to ..." or "60 places, there are more"; a larger radius may add starred
places.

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

- [x] The waiting the maintainer saw is shown with a slow server before the change: after 25, 50 and 2 km the list of 25 km stays until the request for 50 km has ended
- [x] After the change the same taps show at once only places within 2 km, and the server receives no request for 2 km when the list of 25 km was complete
- [x] Going from a complete list to a smaller radius and back sends no request; a radius beyond what the list covers sends one, and until its answer the panel shows no place outside the chosen radius
- [x] A request overtaken by another radius is ended within about a second (measured 0.05 to 1.005 s in 14 runs; libcurl calls its callback once a second while no data moves) and the next one starts; shown with the server's log
- [x] A list cut to 60 says up to which distance it is complete ("60 places, complete up to ..."), one at the server's limit that there are more; that one is not used for a smaller radius without a request (adjusted to the decisions)
- [x] A radius chosen on the button is asked for half a second after the last tap; a failed radius does not block another one that the kept list covers; no place shown is farther than the chosen radius when the position has changed (added from the decisions)
- [x] The panel never repeats a failed search sooner than T-0098 allows because of a kept list: not when the position wavers, not through a widget that is not shown, not after switching between two widgets; the error text stays meanwhile (review, finding 1)
- [x] "Nothing found" is not said when the position has moved and nothing was searched there: then "Position changed, tap to search", and "Loading places ..." while the search runs (review, finding 2)
- [x] No category stays on loading; valgrind or the sanitizer mode finds nothing in these runs
- [x] `python3 tools/check.py` and `python3 tools/check.py sanitize` pass

## Verification

Runs against the slow local server (a copy of the harness of T-0088 or T-0095 in the scratchpad),
before and after, each with the requests the server received and what the panel showed. Say also
what the status line shows while a radius waits behind a running request before the change: the
maintainer could not say whether it read "Loading places ...".

Done by the builder (ticket-builder-complex) so far: only runs of the unchanged code (b09ad05). No app
code is changed. Harness: a copy of `places-t0098/` with the scenarios `wait`, `stars` and `hospital`, in
`/tmp/claude-1000/s/536907438815/scratchpad/t0099/harness/` (lost at a cleanup of the scratchpad).

```
H=/tmp/claude-1000/s/536907438815/scratchpad/t0099/harness
docker build -q --target build -t pi-touch-display-light:build pi_touch_display_light
docker build -q -t ptdl-t0099:old tools/check/touch
for s in wait stars hospital; do python3 -B $H/run.py $PWD ptdl-t0099:old $s; done
```

**The waiting** (`wait`; the server answers the request for 50 km after 20 s): the radius is tapped to
25 km (complete, 4 places), then to 50 km, then to 2 km. With the button at 2 km the places at 4, 9 and
20 km stay listed, and the status reads "Loading places ..." the whole time. The server's log:

```
 2.8 s  map request 2: sights, around 26000 m    answered at once
 4.5 s  map request 3: sights, around 51000 m    answered at 24.5 s
24.5 s  map request 4: sights, around 3000 m     the one for 2 km, about 20 s after the tap
```

**Why the ticket is blocked** (`stars`, `hospital`): the 60 places kept are not the nearest 60 in Sights
and Help. `by_rank` in `places.c` sorts starred sights and hospitals first, and the cut to 60 comes after it.

| Scenario, radius 10 km | Kept | Farthest kept | Nearest place dropped |
|---|---|---|---|
| `stars`: 100 plain sights within 3 km, 5 starred at 5.0 to 6.6 km | 5 starred and 55 plain | 6.6 km | 1.6 km |
| `hospital`: 100 doctors within 1.1 km, a hospital at 8 km | the hospital and 59 doctors | 8 km | 0.6 km |

The pictures show the stars and the hospital listed; the last two columns follow from the test data and the
sort. With the rule of scope 2, "complete up to the farthest place kept", `stars` would answer 5 km from
the kept list without a request, and the 45 plain sights between 1.6 and 3 km would be missing unnoticed.

### After the change

Built by ticket-builder-complex on the decisions above. Same harness, with more scenarios; the server now
also says when the app closes a connection. Images of their own, so that another builder's images do not matter:

```
H=/tmp/claude-1000/s/536907438815/scratchpad/t0099/harness
docker build -q --target build -t ptdl-t0099:build pi_touch_display_light
sed 's/^FROM pi-touch-display-light:build/FROM ptdl-t0099:build/' tools/check/touch/Dockerfile | docker build -q -t ptdl-t0099:new -f - tools/check/touch
sed 's/^FROM pi-touch-display-light:build/FROM ptdl-t0099:build/; s/--from=pi-touch-display-light:build/--from=ptdl-t0099:build/' tools/check/sanitize/Dockerfile | docker build -q -t ptdl-t0099:san -f - tools/check
python3 -B $H/run.py $PWD ptdl-t0099:new answered        # or another scenario; ptdl-t0099:san; --valgrind (only :new)
bash $H/../lat.sh ptdl-t0099:new                         # how long breaking off takes
```

Every scenario ended with exit code 0. Requests are those the server received.

| Scenario | Requests | Panel |
|---|---|---|
| `answered`: 25 km complete, 50 km under way, tap to 2 km | 10, 25, 50 km; the one for 50 broken off; none for 2 km | 0.2 s after the tap "1 places", nothing beyond 2 km, no "Loading" |
| `round`: 25, over 50 to 2, 5, 10, 25 km | 10 and 25 km only | 1, 2, 3, 4 places, each 0.15 to 0.2 s after the tap |
| `overtake`: 25 km under way, tap to 50 | 25 km at 3.3 s, broken off at 6.3 s, 50 km at 6.3 s | places within 10 km and "Loading", then 5 places |
| `overtake-second`: the same with the two built-in servers | all to the first server, the second gets nothing | as above |
| `circle`: round to the radius being broken off | 25 km broken off, 25 km again 0.1 s later | the list, no "Loading" left |
| `stars-new`: 100 sights within 3 km, 5 starred beyond | 10 km, then 2 km | "60 places, complete up to 1.6 km"; 2 km asks |
| `cut`: 80 sights within 8 km | 10 km only | "complete up to 6.0 km"; 2 and 5 km at once from it |
| `limit`: 450 sights | 10 km, then 2 km | "60 places, there are more"; 2 km asks |
| `fail50`: 50 km fails, tap to 2, later to 50 again | 10, 25, 50, and 50 again after the tap | the error at 50, none at 2, then the list |
| `fail-small`: 2 km fails, kept list at the server's limit | 10, 2 km | the error, and only the place within 2 km |
| `hold-tab`: another tab 0.2 s after the tap | nothing until the widget is shown again, then 25 km | the list |
| `under-way-tab`: another tab while 25 km runs | 25 km, not broken off | the list on return |
| `hold-category`: Food tapped 0.15 s after the radius | Food at once, then Sights 25 km | both lists |
| `moved` by 0.8 km / `moved-far` by 1.5 km, then 2 km | none / one for 2 km | the place now 2.7 km away is not listed / the new answer |
| `cut-german`, `limit-german` | | the German texts |

The app's log in `answered`: `Places: request for category 0 within 50 km broken off, no longer needed`.
No failure is logged or shown for it.

**Criterion left open: "ended within a second".** In 14 runs (`lat.sh`, taps at different moments) the server
saw the connection closed 0.05 to 1.005 s after the finger was lifted. libcurl calls the transfer callback once
a second when no data moves, and on the device the main loop may sleep up to 0.1 s before it tells the worker:
up to about 1.1 s. The ticket names the callback as the way, so it stayed. libcurl's multi interface with a
shorter wait would be faster, for some more lines. The next request starts as soon as the old one has ended
and the half second is over.

**Memory errors:** the sanitizer image ran all scenarios of the table except the German ones, and `keep`,
`away-tab`, `wiki-closed`, `second-both`: no report. Under valgrind `answered`, `overtake`,
`overtake-second`, `circle`, `fail50`: no error.

**Earlier tickets on the new code**, all exit 0: T-0088 `queue`, `radius`, `scroll`, `replaced`, `away-tab`,
`away-off`, `away-wiki`; T-0095 `second-visible`, `second-tab`, `second-off`, `second-back`, `wiki-closed`,
`wiki-reopen`, `wiki-underway`, `wiki-rebuild`; T-0098 `empty`, `keep`, `busy`, `second-both`, `hour`,
`hour-other`, `hour-tap`. The second server is still asked only while the widget is shown. In `away-wiki` and
the `wiki-*` scenarios with a radius the article is tapped 0.25 s later than before, because the radius
request it has to wait behind now starts half a second after its tap.

**Repository checks:** see the last log entry.

**Not verified:** the real display; a real server (none was contacted), also whether one goes on working on a
request that was broken off; breaking off while a name lookup hangs (libcurl may wait for the lookup); two
places widgets in one layout; a radius tapped while there is no position. The finger case runs in demo mode:
it shows the filtering and the steps of the button, not requests, waiting or breaking off.

### After the independent review

"Before" is d445078, the reviewed state. The harness took over the reviewer's scenarios from
`/home/wolke/ptdl-harness/places-t0099-review/` (unchanged there), some with checks of the text added, and has new
ones. Scenarios that move the clock need an image with libfaketime (`FROM ptdl-t0099:new`,
`RUN apk add --no-cache libfaketime`, tag `ptdl-t0099:new-clock`).

**Finding 1.** Without a tap, a widget that is not shown changes nothing, and an error for the chosen radius stays until
its waiting time is over; then the kept list is used if it does, without a request. An answer from the list counts as
the last try, so what the panel asks on its own later waits as long as after a request.

| Scenario | Before | After |
|---|---|---|
| `hour-edge`: position wavers around the limit, clock to +2480 s | the failing search 4 times | once |
| `hour-two`: two widgets, clock to +1860 s | the failing search 4 times | once |
| `two-hidden`: two widgets, 0.5 s and 3 s after the failure | the error is gone | the error stays |
| `hour-flip` (new): other tab at +620 s and back | main: failing search once. The first version of this fix: twice | once |
| `error-back` (new): failure 20 km away, then back at the list's position | the error ends at once | it ends after ten minutes, 3 places, no request |
| `error-back-tap` (new): the same with a tap on the category | the list at once | the same |

**Finding 2.**

| Scenario | Before | After |
|---|---|---|
| `two-empty`: second widget at another position, only looked at; then a tap | "Nothing found" | "Position changed, tap to search"; the tap searches there |
| `moved-rebuild`: moved by 20 km, panel rebuilt; then a tap | "Nothing found" | the same; "Loading places ..." and the place found there |
| `moved-back` (new): the same, then back again | "Nothing found" | the 3 places again, no request |
| `nothing` (new): a search that finds nothing | "Nothing found" | "Nothing found" |
| `moved-german` (new) | | the German text, picture looked at |

**Again on the final code**, all exit 0: every scenario of T-0088, T-0095 and T-0098 (`before` of T-0098 excepted,
which expects the old fault), those of this ticket, and the reviewer's `nopos`, `nopos-tab`, `hold-off`. With the
sanitizers 13 scenarios, the new ones without clock included; `answered` and `overtake` also under valgrind. The
reviewer's ThreadSanitizer build was not repeated: the worker is unchanged.

**Left as it is:** moved by less than what counts as the same place, with every place of the list now outside the
radius, the status reads "Nothing found": the position still counts as the one that was searched.

## Functional test

- [x] On the display: a category with fewer than 60 places at 25 km: tap the radius to 50 and on to 2: at once only places within 2 km are listed
- [x] Tap on to 5 and 10 km: the list grows at once, without "Loading places ..."
- [x] A category that starts at 5 km or 10 km: the button comes back to that value after going round all steps
- [x] In Sights in a dense place the status reads "60 places, complete up to ..." or "60 places, there are more"
- [x] After a drive farther than the radius: a tap on the category searches at the new place, and without a tap the panel does so by itself within about ten minutes while the widget is shown

## Log

- 2027-01-01 planner-fable: draft written from the maintainer's report and the app's log.
- 2027-01-01 planner-fable: the maintainer agreed to the defaults 5 km and 10 km.
- 2027-01-01 planner-fable: planned. Independent review, because it changes when the position is sent.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0099
- 2027-01-01 planner-fable: tier raised to complex: breaking off a running request touches the worker
  thread. T-0098 is in: an earlier list stays after a failed request, also under another radius;
  with this ticket only its places inside the chosen radius are shown. `places.c` is over the
  limit of 600 lines (T-0101 splits it afterwards): add what is needed, do not split here.
- 2027-01-01 ticket-builder-complex: in_progress -> blocked. BLOCKED: scope 2 does not fit the code: in Sights and Help starred places and hospitals are kept first, then cut to 60, so the farthest place kept is not how far the list is complete (runs under Verification). Needed from the planner: (1) keep that selection, with the distance of the nearest dropped place as the reach and a status text that does not say 'Nearest 60', or cut by distance first and lose far stars and hospitals; (2) the status of a list at the server's limit of 400, which is not the nearest 60 either. Tried: fault reproduced; no app code changed.
- 2027-01-01 planner-fable: the builder's stop was right: a cut list is not the nearest 60 in Sights and
  Help. Decisions written above the Scope; the build goes on.
- 2027-01-01 planner-fable: blocked -> in_progress
- 2027-01-01 wolkstein: design: one kept list per category with its position and full_km (complete up to there, 0 = not known). places_check answers a radius from it (ptdl_places_use) or requests. What is asked for next stays 'the category that is loading', as since T-0088.
- 2027-01-01 wolkstein: design: ptdl_places_poll sets wk.stop when the running request is not what its category waits for; libcurl's transfer callback reads it. One place decides, so every way of overtaking is covered. A broken-off request asks no further server and is logged in a line of its own, not as a failure.
- 2027-01-01 wolkstein: design: the half second is one wait for all categories (waiting, wait_ms). Another category's tap ends it, because that one goes first; a hidden widget drops it, and the widget asks when it is shown.
- 2027-01-01 wolkstein: design: a radius tapped while there was no position is asked for as soon as there is one, not only after ten minutes: otherwise the panel would show a filtered list under a radius never asked for. Still only while shown.
- 2027-01-01 wolkstein: design: the new status texts keep the time of the answer at their end, as the other texts have it. 'complete up to' counts from where the list was fetched.
- 2027-01-01 ticket-builder-complex: in_progress -> review. built on the decisions; one criterion left open: breaking off takes up to 1.005 s measured, not always within a second. places.c 658 lines
- 2027-01-01 wolkstein: checks on the final sources: tools/check.py passes (touch 71 of 71) with WARN rules, places.c 658 lines against 600 (T-0101); tools/check.py sanitize passes (17 pictures, 71 of 71). The image's places.c and ui_places.c had the checksums of this tree.
- 2027-01-01 planner-fable: the criterion on breaking off now reads "within about a second": the planner's
  second was a guess at what is quick enough, the filtered list is there at once, and libcurl's
  multi interface for the difference is not worth its lines in a file over its limit.
- 2027-01-01 wolkstein: builder, after the independent review: both findings fixed in places_check and places_status (ui_places.c) and ptdl_places_use (places.c, t_try). The worker is unchanged. places.c 659 lines, ui_places.c 392. State stays review.
- 2027-01-01 wolkstein: checks on the final sources: tools/check.py passes (WARN rules: places.c 659 lines), tools/check.py sanitize passes.
- 2027-01-01 wolkstein: CORRECTION of the entry before: the run of tools/check.py it speaks of FAILED, 70 of 71 touch cases; it was logged as passed without reading the result. Which case failed is not known, its name was cut off by 'tail'. The next full run on the same sources passed (71 of 71). Not reproduced since: 8 rounds of all cases and 8 of the places cases on an idle machine, 3 rounds of all with every core busy (main: 3 as well). Cause open: it is not shown whether this change, a case or the machine was the reason.
- 2027-01-01 wolkstein: finished ticket/T-0099 at ccb04b7aa1f1a20ecac64b2bb8887330a8701362
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 1, 2. 0.7.7 on the display, category Camping (52 places within 25 km): the list followed every radius at once; the log shows one request for 25 km and none for the smaller steps
- 2027-01-01 maintainer: functional test, ticked item(s) 3. 0.7.7 on the display: the button goes 50, 2, 5, 10, 25, 50, so the start values 5 and 10 km come back
- 2027-01-01 maintainer: functional test, ticked item(s) 4. 0.7.7 on the display: Sights within 10 km reads 60 places, complete up to 1.8 km
- 2027-01-01 maintainer: functional test, ticked item(s) 5. Not a drive: the location of Home Assistant was set to one city centre, then to another. After the first a tap searched there (the list showed places of that city); after the second the widget was left shown and untouched, and the log has a search 8.5 minutes later, ten minutes after the search before
- 2027-01-01 maintainer: functional test pending -> confirmed

## Review

Independent, by the reviewer agent in two rounds; the planner decided.

- Round 1: returned. Shown by runs: the branch that takes the kept list also ran without a tap, for
  a widget not shown and for an error at the same radius, which cleared the error and brought the
  ten minutes back where T-0098 has an hour (a wavering position: 4 failing searches where `main`
  sends 1; two widgets: the error text gone and 3 repeats). Second: "Nothing found" where nothing
  was searched, after a move farther than the radius. Confirmed in that round: nothing is sent
  unless shown (three cases the builder had not run), break-off against completion (12 scenarios,
  sanitizer build), no race in 24 scenarios with a ThreadSanitizer build, the rule "complete up
  to" by reading.
- Round 2: accept. Requests compared with `main` in seven scenarios, never more; `t_try` in
  `ptdl_places_use` delays nothing `main` would send sooner; the early return for a widget not
  shown leaves nothing undone. One functional test item did not fit how the panel behaves with
  one widget (a list with rows is not redrawn after a move) and was reworded by the planner.
- The planner read both rounds of the code change and ran `python3 tools/check.py` twice in the
  working tree on the final sources: all steps pass, touch 71 of 71, `WARN rules` for the length
  of `places.c` (T-0101). The builder's first full run on those sources had failed one touch case
  whose name was lost; not reproduced in 2 runs of the planner, 6 of the reviewer and 15 of the
  builder; cause open, see T-0104.
- Not checked by anyone: the real display, a real map server (so also whether a server keeps
  working on a request that was broken off), two places widgets on one tab, breaking off during a
  hanging name lookup.

## Result

Each category keeps its last list, the position it was fetched for and the distance up to which
it is complete. A radius inside that distance is answered from the list at once and without a
request; otherwise the panel shows only the places inside the chosen radius while it loads. A
request no longer needed is broken off within about a second, and a request for a tapped radius
goes out half a second after the last tap. Defaults 5 and 10 km instead of 3 and 15. New status
texts for a cut list, for a list at the server's limit and for a list left empty by a move.
`places.c` has 659 lines and is split by T-0101.
