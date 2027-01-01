---
id: T-0091
title: Findings of the read of the whole code that are doubts or hardening
type: investigation
state: draft
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [pi_touch_display_light/src/ha.c]
commits: []
---

## Goal

The read of the whole code (T-0082) found, besides the faults that have tickets of their own,
points that are doubts, need a try, or harden the app against input that Home Assistant and the
map servers do not send today. They are kept here so that none is lost; each becomes a ticket when
it is taken up.

## Context

Each with where it is and how sure the reader was. None was reproduced.

**Input that should not come**
- `ha.c`, `apply_entities`: `ptdl_entity_get(it->string)` without a check; if `"a"` or `"c"` of an
  event is an array, the key is NULL and the app crashes. Certain; Home Assistant does not send it.
- `ui.c`, `state_number`: takes everything `strtod` takes. `nan` and `inf` reach gauge, bar and
  trip (casts of NaN are undefined; a trip that pauses on NaN stores `null`). A `value` widget
  shows a text state that looks like a number reformatted ("0042" as "42", "0x10" as "16").
- `places.c`: Overpass answers a query that ran into its time limit with HTTP 200, few or no
  elements and a `remark`; the app takes it as "nothing found" for 24 hours. Likely.
- `places.c`: `out ... 400` limits in the server's order, not by distance; with 400 or more
  matches the list is not the nearest, and places mapped as areas may be missing. Likely.
- `places.c`: redirects are followed without limiting the protocols, and `places_server` may be
  `http://`. A doubt. The worker thread has the default stack (128 kB with musl) while the JSON
  parser recurses up to 1000 levels. A doubt, needs measuring. The Wikipedia text is copied
  without a limit of its own.
- `ha.c`: a failed `get_states` leaves the editor's entity list on "loading" until the next
  reconnect. A state longer than 63 bytes is cut.

**What the editor accepts and the app changes in silence**
- `screen_off_minutes` above 720 is ignored (the display never switches off); more than 8 tabs,
  48 widgets, 24 footer buttons, 8 zones; no widget at all becomes the default layout; `decimals`
  outside 0 to 4; `max <= min`; a trip meter of size third or quarter; names, units and entity ids
  longer than their fields, cut possibly inside a character.

- From T-0089: in WebKit (Safari, the Home Assistant app on iOS) the first click on Save is lost
  while a field with unsaved typing has the focus, because `render()` sets the button's text again
  between mouse-down and mouse-up; the second click saves. The builder's probe: set the text only
  when it differs.
- From T-0089: what is typed while "Discard" loads is dropped when the answer arrives.
- From T-0089: the editor check uses a stand-in page that behaves like Chromium; a fault of one
  browser engine is not seen by it. A check in real engines exists only outside the repository.
- From T-0089: on the panel a long tab name is clipped at both ends of its button.

- From T-0092: the sanitizer mode runs the renders and the touch cases, not the mock test and not
  the editor's server: `web.c` and the parsing of real server answers in `places.c` never run with
  the sanitizers (the second is for T-0097).

- From T-0096: the build on Ubuntu (gcc 13) gives two `-Wformat-truncation` warnings the Alpine
  build does not: `main.c:340` (`touch_used[160]`, a shown and logged text may be cut) and
  `integrations/aferiy_p280/ui_aferiy_p280.c:123` (`"%s h"`). The five `gcc -fanalyzer` reports
  (`ui.c:166/246/322`, `png_out.c:57`, `ha.c:546`) were judged false by the builder and not checked
  by a second reader. Unchecked: whether `actions/checkout@v4` in the workflows is out of date
  (see T-0100).

- From T-0083: a wide trip meter whose source has no unit shows its price with a slash at the
  end ("41,9 ct/"); seen in a scratch layout in demo mode, the same before that ticket.
- From T-0108: the host of a map server is logged as everything between `://` and the next `/`
  (`places_fetch.c`, also in `places.c` for the success line). A server of one's own given as
  `http://user:password@host/...` is so logged with its credentials.
- From the device test of 0.7.7 (2027-01-01): the log line "Places: the map server did not answer
  (...)" names neither the category nor the radius, and it gives only what the last server said:
  the reason of a server asked before it is lost unless it sent a remark (`err` is overwritten in
  the loop in `places.c`). Seen: one line "(unexpected answer)" that could not be matched to a
  tap, and a too-large search where only the second server's remark is in the log.
- From T-0099: taps on the radius more than half a second apart can start and break off about one
  request a second, where before a new radius waited for the running one; whether a public server
  minds is not known. After a move the rows of a list keep their old distances until the list is
  redrawn (so on `main` too); redrawing at once would show "Position changed, tap to search" as
  `DOCS.md` suggests but resets the scroll position. With less than "the same place" of a move and
  every place outside the radius the panel still says "Nothing found". After a failed search
  elsewhere the error stays for its waiting time although the kept list would do.

**Trip meter**
- The reading of the source is stored only at start, reset and a change of the price. If the
  source starts again from 0 while the app is down, what the running trip had counted is lost.
- One reading of 0 from the source (a template sum with a part missing) counts as a reset and the
  trip jumps. Home Assistant treats a rising total the same way. A doubt whether it is a fault.
- Running time and "since" follow the wall clock: a start before the clock is set (no network time
  after a power cycle) adds the jump to the time.
- Two trip widgets with the same entity and name share one record; the last save wins.

**Places**
- The list's distances are refreshed only with a new request, so after a drive of up to 7.5 km
  (radius 50) list and detail disagree.
- Two findings of the review of T-0088 (an article asked for after its detail was closed; the
  second map server asked while nobody looks) have a ticket of their own: T-0095.
- From the review of T-0088: a radius tapped while the position is missing can show the list of
  the old radius under the new one.
- From T-0088: two places widgets share the place of the open detail (`pl_item`), so the first
  one's detail can get the other one's article.
- No check in the repository covers requests that wait (the demo mode never waits); the harness
  with a slow server is outside the repository.
- The results of a category keep the memory for all elements the server sent (up to about 265 kB),
  though 60 are used: up to 1.9 MB over seven categories.

**Running and logging**
- `ws.c`: a send can wait 3 s when the other side stops reading, several times in a row.
- `ws.c`: "server refused the upgrade" is logged with every attempt, every 5 s, while Home Assistant
  Core is down; the other "cannot connect" line is logged once.
- `ws.c`: what arrives together with the end of the connection is dropped, so a refused login can
  be logged as a lost connection.
- `ha.c`: `setenv("TZ")` at every connect while the places thread may read the environment.
- `ha.c`/`ws.c`: opening the editor fetches all states in one message; the buffers keep their
  largest size until the next reconnect. An estimate of 10 to 15 MB at the peak, not measured.
  Of interest for T-0080.
- `config.c`: files are written through a temporary file and `rename` without `fsync`; after a
  power cut right after the first save a file can be empty.
- `main.c`: the display-off timer uses `lv_display_get_inactive_time`, a 32-bit difference since the
  last touch. After 49.7 days without any touch it should start again at 0 and switch the display
  on for `screen_off_minutes`. Seen by the builder of T-0085 from the code, not reproduced.
- Small: `-0.04` with one decimal shows `-0.0`; the trip's minute refresh can skip a minute; log
  lines of two threads can mix.

## Scope

To be split when planned.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Functional test

_None yet._

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.

## Result
