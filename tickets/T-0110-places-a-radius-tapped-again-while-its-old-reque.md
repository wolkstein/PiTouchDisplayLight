---
id: T-0110
title: Places: a radius tapped again while its old request still runs on the server is refused
type: bug
state: ready
tier: standard
review: independent
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/decisions.md, docs/development/building.md, pi_touch_display_light/src/places.c, pi_touch_display_light/src/places_fetch.c, pi_touch_display_light/src/places_fetch.h, pi_touch_display_light/src/ui_places.c, tools/check/fuzz/places.c]
commits: []
functional_test: pending
---

## Goal

After quick taps on the radius button the places widget can show "Map service not reachable"
although the service is there. The cause is shown: the map server refuses a search that is the
same as one it is still working on, and the app has just broken off exactly that one. The app
shall understand this answer, wait and ask again by itself, and say in its log what the server
said.

## Context

Seen on the device with 0.7.8 on 2027-01-01 (log lines about the display only; the first built-in
server answered HTTP 504 all evening, so every search went on to the second):

```
21:22:54 Places: request for category 0 within 25 km broken off, no longer needed
... four more requests broken off within four seconds ...
21:23:00 Places: no full answer from ovp.dresel.systems: HTTP 200, 646 bytes, type text/html; charset=utf-#, begins "<?xml version="#.#" encoding="UTF-#"?> <!DOCTYPE html PUBLIC "-//W#C//DTD XHTML "
21:23:00 Places: no list for category 0 within 25 km (unexpected answer)
```

Reproduced by the planner from a PC with the neutral test position: four identical requests
broken off after one second each, then the same request once more. The answer was HTTP 200,
`Content-Type: text/html; charset=utf-8`, 646 bytes, the error page of Overpass:

```
<p><strong style="color:#FF0000">Error</strong>: runtime error: open64: 0 Success /osm3s_osm_base Dispatcher_Client::request_read_and_idx::duplicate_query </p>
```

So: a request broken off on our side goes on running on the server (up to the 25 s of
`[timeout:25]` in the query), and while it does, the same query text from the same address is
refused as `duplicate_query`. The radius button goes round (2, 5, 10, 25, 50), so a user who taps
on quickly comes back to a radius whose request was broken off seconds before.

How the code treats it today (`places_fetch_map()` in `places_fetch.c`): the page is no JSON, so
`parse_places()` finds neither a list nor a `remark`; the search ends as "unexpected answer", the
category goes to `PTDL_PL_ERROR` and is tried again by itself only after ten minutes
(`places_check()` in `ui_places.c`), or on a tap.

The same page format carries other messages of Overpass too (for example `rate_limited`, or a
timeout). Those are not observed here and are not to be guessed at: only their text is logged.

Not to be done: changing the query text to get past the server's check. The check protects a
public server that asks for restraint.

## Scope

1. Reading the page (`places_fetch.c`): when a body is not JSON and contains
   `Error</strong>:`, the text after it up to the next `<` is taken as the server's remark, cleaned
   by `for_log()` like every other text of a server, and logged in the existing line
   "Places: no full answer from <host>: <remark>". The line with length, type and first characters
   stays for bodies that are not such a page.
2. Waiting (`places.c`): when the last server asked said `duplicate_query`, the search is not a
   failure. The category stays on loading, and the same request is sent again after 5 seconds,
   at most 6 times (30 s, a little more than the server works on a query). After that it is the
   failure it is today. The result needs one more field for this (as `too_large`).
   - The existing rules hold for every repeat as for a first request: nothing while no places
     widget is shown, the request of another category or radius tapped meanwhile comes first and
     ends the waiting, and a break-off ends it too.
   - A repeat starts with the first server again, as every request does.
   - One log line when the waiting starts: "Places: the map server still works on the same
     search for category %d within %d km, asking again in 5 s"; none per repeat.
3. The fuzz target (`tools/check/fuzz/places.c`) gets a seed with such a page, and its stand-in
   must not make a run wait in real time (look at how it treats `WAIT_MS`).
4. A touch case or a stand-in run shows: break off a request, ask the same again, the stand-in
   answers with the page twice and then with a list: the widget shows "Loading places ..." all the
   time and then the list.
5. `CHANGELOG.md` and the next free version (0.7.10 if the dictionaries went out as 0.7.9), `DOCS.md` if it describes what the widget does when the
   service does not answer, `architecture.md` where it describes the worker.

Not part of it: the wait of half a second after a tap, the texts on the display, tiles (T-0109).

## Acceptance criteria

- [ ] The page above leads to a log line with the host and
      "runtime error: open##: # Success /osm#s_osm_base Dispatcher_Client::request_read_and_idx::duplicate_query"
      (digits masked as everywhere)
- [ ] After that answer the category stays on loading and the request is repeated after 5 s;
      a list that then comes is shown; after 6 refused repeats the widget shows the failure as today
- [ ] No repeat is sent while no places widget is shown, after the radius or category was changed,
      or after the position moved; shown by runs, with the number of requests the stand-in saw
- [ ] Any other message in such a page is logged and treated as a failure as today
- [ ] `python3 tools/check.py`, `python3 tools/check.py sanitize` and
      `python3 tools/check.py fuzz 60 places` pass; both places files stay under 600 lines

## Verification

A local stand-in server named by the app's option for a map server of one's own, answering with
the page above (with "49.41,8.69" added to its text to show the masking) a set number of times,
then with a list; count the requests it sees in each scenario of the acceptance criteria.
Write each check's whole output to a file and read result lines and exit code; never pipe a
check through `tail` or `head`; one check at a time (T-0107).

Not verifiable without the device: the real servers.

## Functional test

- [ ] On the display: tap the radius quickly round to a value it had seconds before and leave it: the list comes after a short while, without "Map service not reachable"
- [ ] The log then has the line that the map server still works on the same search

## Log

- 2027-01-01 planner-fable: written from the log of 0.7.8 (T-0108) and a reproduction with the
  neutral test position.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending

## Result
