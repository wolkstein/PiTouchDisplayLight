---
id: T-0108
title: Places: a failed search says too little in the log to find its cause
type: bug
state: done
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/places.c, pi_touch_display_light/src/places_fetch.c, pi_touch_display_light/src/places_fetch.h, tools/check/fuzz/places.c]
commits: [f17fcab]
functional_test: confirmed
---

## Goal

When a search of the places widget fails, the app log must say enough to find out why: which
category and radius, which server, and what that server answered. Today it does not, and a
failure seen twice on the device on 2027-01-01 (version 0.7.7) cannot be explained from the log.
This ticket makes the program tell more. It does not try a fix: the cause is not known.

## Context

Seen in the app log of 0.7.7 on the device (lines about the display only, nothing private in them):

```
20:16:09 Places: request for category 2 within 50 km broken off, no longer needed
20:16:21 Places: the map server did not answer (unexpected answer)
...
20:23:11 Places: request for category 4 within 50 km broken off, no longer needed
20:23:14 Places: request for category 4 within 25 km broken off, no longer needed
20:23:15 Places: the map server did not answer (unexpected answer)
```

The display then showed the general text that the map service cannot be reached. In between, a
search after a break-off did succeed (20:21:42 broken off, 20:22:12 60 results), so a break-off
is not always followed by a failure.

How the code works today (since T-0101 the loop over the servers is `places_fetch_map()` in
`places_fetch.c`; the result goes to `places.c` through `places_result_t` in `places_fetch.h`):

- `http()` returns the HTTP status, or 0 with a libcurl text in `err`.
- Status 200 with a body `parse_places()` accepts: success.
- A body with a `remark` of Overpass: `note[i]` keeps it for the log, `err` is "no full answer".
- Anything else with a status: `err` is "unexpected answer" for 200, else "HTTP <status>".
- `err` is overwritten by each server, so only the last server's reason reaches the log line
  "Places: the map server did not answer (%s)" written in `ptdl_places_poll()` of `places.c`. That line names
  neither category nor radius nor server.

So "unexpected answer" means: the last server asked sent status 200 with a body that is neither
a list nor a remark. What the body was, and what the server before it said, is lost.

Guesses, none shown by evidence, recorded so they are not mistaken for findings:

- A public server answers a new request with a page of its own (busy, too many requests) while
  the request broken off just before still holds its slot there.
- The second failure came one second after a break-off: too fast for a search, which fits an
  answer that is not from the search at all.

A privacy rule applies: the request carries the position, and a server may repeat parts of a
request in an error page. Nothing of the position may reach the log, since log lines are copied
into tickets and public issues.

## Scope

In `places_fetch.c`, `places_fetch.h` and the log lines of `ptdl_places_poll()` in `places.c`:

- Keep the reason of every server asked, not just the last one, and log one line per server that
  failed, in the manner of the existing "no full answer from <host>: ..." lines: host, then the
  reason (libcurl text, "HTTP <status>", or for status 200 without list and remark: the length of
  the body, its content type, and the first 80 characters of the body).
- In those 80 characters every digit is replaced by `#` and every control character or byte
  outside printable ASCII by a space, so no coordinate and no broken text reaches the log.
- The closing line names category and radius:
  "Places: no list for category %d within %d km (%s)".
  The line for a skipped second server gets category and radius the same way.
- The same for Wikipedia is not part of this ticket.

- The head comment of `places_fetch.c` gets a pointer to the privacy rules in the head of
  `places.c` (position only for a places widget, rounded, a second server only while one is
  shown, Wikipedia gets a title only): the code that sends is in this file now. Asked for by the
  review of T-0101.

Not part of it: any change to when requests are sent, broken off or repeated, and the texts on
the display. The existing field `note` of the result may be widened or reused for the reasons;
both files must stay under 600 lines.

## Acceptance criteria

- [x] A failed search logs one line per server that failed, with the host and the reason
- [x] For status 200 without list and remark the line has length, content type and the cleaned
      first 80 characters of the body
- [x] No digit of a body reaches the log; shown with a test body that contains a coordinate
- [x] The closing line names category and radius
- [x] The fuzz target for places still builds and runs (`python3 tools/check.py fuzz 20 places`)
- [x] `CHANGELOG.md` line and version 0.7.8 (`config.yaml`, `ptdl.h`, and where else
      `architecture.md` says a bump goes), since a user reads the log
- [x] `python3 tools/check.py` passes

## Verification

With a local stand-in server, named to the app by its option for a map server of one's own
(`ptdl_info.places_server` in the code; `DOCS.md` names the option), that
answers 200 with an HTML page containing "49.41,8.69", then with one answering 503, then with one
that closes the connection: the log lines are as described and contain no digit of the body.

Run on 2027-01-01 by the builder, on amd64, with a local stand-in server only (no public server asked):

- Snapshot runs of a places panel at 49.41,8.69 with `places_server` on the stand-in: 200 with an HTML page
  containing the position, 200 with a NUL byte and no content type, 200 with an empty body, 503, connection
  closed, an Overpass remark that contains the position, and a good answer. Log lines as described; every
  digit of body and content type shows as `#`.
- Failed first server, then success: a copy of the app outside the repository whose two built-in servers
  point to the stand-in. One "no full answer" line for the first, then the result line of the second.
- `python3 tools/fuzz.py --replay` of the seeds `broken-off` and `second-server` with `places`: a request
  broken off by the app gives no server line; an HTTP 504 of the first server does.
- `python3 tools/check.py fuzz 20 places`: PASS. `python3 tools/check.py sanitize`: PASS.
- The closing line for a skipped second server was not produced in a run; it was only compiled.
- Not checked: the real servers, and the device.

Also done: the digits of an Overpass remark are masked too (it is part of the body), so its times and sizes
read as `##` in the log.

## Functional test

- [x] On the display: when a search fails again, the log names the server and what it answered; hand the lines to the planner

## Log

- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0108
- 2027-01-01 ticket-builder: in_progress -> review. Log names category, radius, and host and reason of every failed server; digits of answers masked; 0.7.8
- 2027-01-01 wolkstein: finished ticket/T-0108 at 82ee9ef51ee45ad125596f2150516dcc7d019b4b
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 1. 0.7.8 on the display after quick taps on the radius: the log names the server, HTTP 200, 646 bytes of text/html; with it the planner reproduced the answer and read its message (T-0110)
- 2027-01-01 maintainer: functional test pending -> confirmed

## Review

By the planner, who did not build it: accept.

- Read the whole diff. The conditions of the loop over the servers, `err` (and so the texts on the
  display), `too_large` and the break-off are as before; new are the reasons per server in `note`,
  the masking in `for_log()` and the content type kept by `http()`.
- The masking is applied to everything that comes from a server's body or headers: the first 80
  characters, the content type and the remark of Overpass. The builder's runs with a stand-in that
  repeats "49.41,8.69" show only `#` in the log. Accepted with it: "after 26 seconds" of a remark
  now reads "after ## seconds".
- Run by the planner in the working tree: `python3 tools/check.py` exit 0, all nine steps PASS
  without WARN (17 pictures, touch 71 of 71). The sanitizer run, the fuzz run and the stand-in runs
  are the builder's.
- Not verified: real map servers, the device, the closing line for a skipped second server
  (compiled only).
- Found by the builder, older than this ticket: a map server of one's own given as
  `http://user:password@host/...` is logged with the credentials. Noted in T-0091.

## Result

With 0.7.8 a failed search leaves one log line per map server with the host and what it answered,
and a closing line with category and radius. What the servers answered on the device after a
break-off is still to be seen: that is the functional test.
