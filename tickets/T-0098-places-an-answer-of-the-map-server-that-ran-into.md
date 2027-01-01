---
id: T-0098
title: Places: an answer of the map server that ran into its limit is shown as an empty list
type: bug
state: done
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, docs/development/workflow.md, pi_touch_display_light/src/places.c, pi_touch_display_light/DOCS.md]
commits: [f604fa8]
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

- [x] The cause is shown with an answer of a real server to the neutral test position, or the ticket stopped as the Context says
- [x] A local server that answers with `elements` empty and a `remark` gives an error on the panel and in the log, not an empty list; shown before and after the change
- [x] After such an answer a tap on the category asks again
- [x] `python3 tools/check.py` passes
- [x] After a "search too large" failure the app asks again by itself at most once an hour (added by the planner at review); a tap or another radius asks at once; any other error keeps its ten minutes

## Verification

The real answer (its `remark`, not its places), and runs against a local server: the harness of
T-0088 is in `/home/wolke/ptdl-harness/places/`, outside the repository; work on a copy.

Done by the builder (ticket-builder). All commands from the working tree.

**Cause, with real servers** (2027-01-01, two requests in all). The query as `fetch_places` builds it
for sights over 50 km (`[out:json][timeout:25]`, `around:51000,49.41,8.69`, `out tags center 400`),
POSTed with curl and a generic client name:

| Server | Answer |
|---|---|
| overpass.private.coffee | HTTP 504 after 0.1 s, an HTML error page ("too busy"): a failure for the app already |
| ovp.dresel.systems | HTTP 200 after 28.1 s, `elements` empty (0), `remark`: `runtime error: Query timed out in "query" at line 1 after 27 seconds.` |

The second is the suspected case: the code before this change counts it as "0 results".

**What was chosen**

- A text of its own, "Search too large for the map service" / "Suche zu groß für den Kartendienst",
  when the remark says `timed out` or `out of memory`: the service was reached, so "not reachable"
  would be untrue, and it tells the user that a smaller radius helps. A busy server can also run into
  the time limit on a smaller search; the text is then less apt. Any other `runtime error` is a failed
  try too and shows "Map service not reachable".
- With two servers the last one asked decides the text, as it decides the logged error.
- Every remark is logged with the server's name, also when the next server then answers. The worker
  hands it to the main loop, which alone writes the log. The remark is cut to 139 bytes, and
  control characters become spaces.
- A `remark` that does not start with `runtime error` changes nothing.

**Against a local server, before and after.** Harness: a copy of `places-t0095/` with the scenarios
below, in `/tmp/claude-1000/s/536907438815/scratchpad/t0098/harness/` (outside the repository, lost
at a cleanup of the scratchpad); `run.py` and `srv/server.py`, plan key `answers` = remark and number
of places per request. Containers with `--network none`, position `49.41,8.69`.

```
H=/tmp/claude-1000/s/536907438815/scratchpad/t0098/harness; O=$(mktemp -d)
git archive 4fd22f4 pi_touch_display_light tools | tar -x -C $O
docker build -q --target build -t pi-touch-display-light:build $O/pi_touch_display_light
docker build -q -t ptdl-t0098:old $O/tools/check/touch
docker build -q --target build -t pi-touch-display-light:build pi_touch_display_light
docker build -q -t ptdl-t0098:new tools/check/touch
for v in old new; do for s in before empty memory partial keep busy notice second-good second-both german; do
  echo "== $v $s"; python3 -B $H/run.py $PWD ptdl-t0098:$v $s; done; done
```

| Scenario (answer of the server) | Old code | New code |
|---|---|---|
| `before` (empty, timed out; a tap 6 s later): expects "Nothing found" twice | exit 0: "Nothing found", `0 result(s)`, one request | exit 1 at `see Nothing found` |
| `empty` (the same): expects the error, then a list after the tap | exit 1 at `see Search too large` | exit 0: error on panel and in the log, the tap at 6 s sends a second request, its list is shown |
| `memory` (empty, out of memory) | exit 1, "0 result(s)" | exit 0, error |
| `partial` (1 place and a remark) | exit 1, "1 result(s)" | exit 0, error, the part is not shown |
| `keep` (a good list, then a failure at 25 km) | exit 1, `0 result(s) ... within 25 km` | exit 0, error, the list from before stays |
| `busy` (another runtime error, longer than the cut) | exit 1, "0 result(s)" | exit 0, "Map service not reachable", log line cut |
| `notice` (`runtime remark:`, 1 place) | exit 0, list | exit 0, list |
| `second-good` (built-in servers; first fails, second good) | exit 1, second not asked | exit 0, list from the second, the first's remark logged |
| `second-both` (both fail) | exit 1, second not asked | exit 0, both remarks logged, error |
| `german` | exit 1 | exit 0, the German text |

The log of the new code for `second-both`:

```
Places: no full answer from overpass.private.coffee: runtime error: Query timed out in "query" at line 1 after 27 seconds.
Places: no full answer from ovp.dresel.systems: runtime error: Query timed out in "query" at line 1 after 27 seconds.
Places: the map server did not answer (no full answer)
```

- `empty`, `second-both` and `keep` also with `--valgrind` on the new code: exit 0.
- Pictures looked at: `out/old/before/panel.png` ("Nothing found"), `out/new/german/panel.png`,
  `out/new/keep/panel.png`.
- Scenarios of T-0088 and T-0095 on the new code (`second-visible`, `second-tab`, `queue`, `radius`,
  `away-tab`, `wiki-closed`): exit 0, requests as recorded there. The others were not repeated.

**Repository checks**

- `python3 tools/check.py`: no step fails (render 17 pictures, touch 70 of 70). One `WARN  rules`:
  `places.c` has 614 lines, the limit is 600 (584 before). The limit was not raised and the file not
  split: for the planner to decide.
- `python3 tools/check.py sanitize`: build, render and touch (70 of 70) PASS. The failure path is not
  among them; it was run under valgrind as above.

**Once an hour after "search too large"** (added at the planner's review). `places_check`, on its own
path only: the wait is 3600 s instead of 600 s while the category has failed with `too_large`, the
radius is the same and the position has not moved far. A tap does not go through that test.

Shown with the clock moved by `libfaketime` (as `tools/check.py` adds it), monotonic time left real.
`run.py` rewrites the timestamp file when the finger reaches a `shot jN` step, which puts the wall
clock N seconds ahead; real seconds add to that. Old is the first commit of this ticket, 795562d.

```
H=/tmp/claude-1000/s/536907438815/scratchpad/t0098/harness; O=$(mktemp -d)
git archive 795562d pi_touch_display_light tools | tar -x -C $O
for v in old new; do src=.; [ $v = old ] && src=$O
  docker build -q --target build -t pi-touch-display-light:build $src/pi_touch_display_light
  docker build -q -t ptdl-t0098:$v $src/tools/check/touch
  printf 'FROM ptdl-t0098:%s\nRUN apk add --no-cache libfaketime\n' $v | docker build -q -t ptdl-t0098:$v-clock -
done
for s in hour hour-other hour-tap; do for v in old new; do python3 -B $H/run.py $PWD ptdl-t0098:$v-clock $s; done; done
```

| Scenario | Old (795562d) | New |
|---|---|---|
| `hour` (always timed out; clock to +300, +700, +1800, +3500, +3610, +4300, +7300 s) | 6 requests: at the start, +700, +1800, +3500, +4300, +7300 | 3 requests: at the start, +3610, +7300 |
| `hour-other` (another runtime error; +599, +601) | second request at about 600 s | the same |
| `hour-tap` (timed out; +100, then a tap on Sights, then the radius) | 3 requests, both touches ask at once | the same |

Not shown by a run: that a position that has moved far, or another radius without a tap, still asks
after ten minutes. The harness has a fixed position; both follow from the condition as read.

**Not verified:** the real display; the new app against a real server (the real answer was fetched
with curl); the out-of-memory remark from a real server (its wording is from knowledge of Overpass);
a server that sends a partial list.

## Functional test

- [x] On the display: sights with a radius of 50 km show a list or a message that the service could not answer, not an empty list
- [ ] If the message appears: a tap on Sights shows "Loading places ..." again

## Log

- 2027-01-01 planner-fable: written from the log of the maintainer's device; the point was in T-0091 as
  a doubt and is now seen.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0098
- 2027-01-01 ticket-builder: functional test pending -> pending
- 2027-01-01 ticket-builder: in_progress -> review. a runtime-error remark is a failed try, logged and shown; version 0.7.7; places.c is 614 lines, over the 600 warning limit
- 2027-01-01 ticket-builder: planner's review: after "search too large" the app asks again by itself only once an hour; any other error keeps ten minutes. State stays review.
- 2027-01-01 wolkstein: finished ticket/T-0098 at b2873bb390c3c1e0955e35bfeb9d27291fbfe7e4
- 2027-01-01 planner-fable: reviewed. First version returned with one point, which the builder had
  named himself: a search that was too large was repeated every ten minutes while the widget was
  shown, each time sending the position to servers likely to fail again; now once an hour, a tap
  asks at once. Read both commits; `python3 tools/check.py` in the working tree passed in all
  steps (touch 70 of 70) with `WARN rules`: `places.c` has 614 lines against 600, taken up by
  T-0101 and not worked around here. The runs against the local server and the two requests to
  real servers were not repeated by the planner. Left for T-0099: an earlier list stays under the
  label of the new radius. Accepted.
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 1. 0.7.7 on the display: Camping within 50 km shows the text that the search is too large; the log has the server's remark 'Query timed out' at that time

## Result

The cause was shown with a real server and the neutral test position: sights within 50 km came
back with HTTP 200, no elements and a remark `runtime error: Query timed out`. Such an answer is
now a failed try: the log names what each server said, the next server is asked, the panel reads
"Search too large for the map service" when the remark speaks of time or memory, an earlier list
stays, and a tap asks again; on its own the panel asks again once an hour. Version 0.7.7. Not
seen: the new app against a real server, and the real display.
