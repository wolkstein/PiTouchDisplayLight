---
id: T-0101
title: Split places.c: it is over the limit of 600 lines
type: chore
state: done
tier: standard
review: independent
created: 2027-01-01
updated: 2027-01-01
depends: [T-0099]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/places.c, pi_touch_display_light/src/ptdl.h, tools/check/fuzz/places.c]
commits: [6b7b290]
---

## Goal

`places.c` is back under the limit of 600 lines that the rules check, by a split along a line that
makes both parts easier to read, with no change in behaviour.

## Context

- With T-0098 the file has 614 lines (584 before); `python3 tools/check.py` reports `WARN rules`.
  T-0099 adds to it. The limit was neither raised nor worked around; the maintainer confirmed on
  2027-01-01 that the size of a file matters and that a split is the answer.
- A candidate line, to be checked against the code as it is after T-0099: what talks to the
  servers and reads their answers (building the query, the transfer, `parse_places`, the Wikipedia
  text) in a file of its own, and the categories, the worker's hand-over and the requests that
  wait in `places.c`. The parsers then also stand alone for the fuzzing of T-0097.
- `docs/development/architecture.md` lists the files with their line counts and says what goes
  where; it changes with the split.
- `ui_places.c` should be looked at with it: say how far it is from the limit.

## Scope

The state on 2027-01-01 after T-0099, T-0102 and T-0103: `places.c` has 660 lines, `ui_places.c`
400 (far enough from the limit, it is not touched).

The line of the split: **what talks to the servers and reads their answers** moves to a new file
`places_fetch.c`; **what the app keeps and decides** stays in `places.c`.

To `places_fetch.c` (in the order they have today):

- `USER_AGENT`, `MAX_BODY`, `OUT_LIMIT`, `NSERVERS`, `default_servers`, the table `kinds` with
  `ptdl_place_kind()`, the table `queries`
- the helpers `put`, `add`, `tag`, `is`, the transfer (`buf_t`, `on_data`, `on_progress`, `http`)
- `by_rank`, `fill_info`, `parse_places`
- the part of `fetch_places()` that builds the query, asks the servers in turn and reads the
  answer, and the part of `fetch_wiki()` that builds the address, asks and reads the text

In `places.c` stay: the geometry, `job_t`'s use, `cats`, `wiki`, `wk` with its mutex, `worker`,
`start_next`, `demo_fill`, and everything under "interface".

The two files meet in a header `places_fetch.h` that only these two files include (as the
`ui_*.h` headers are used; nothing of it goes into `ptdl.h`). It declares:

- `job_t` (renamed if a name without prefix in a header bothers the rules check)
- a result of a map search (what `fetch_places()` writes into `wk` today: ok, skipped, stopped,
  items, n, full_km, too_large, note, country, err, server) and the function that fills it
- the function for the article: job in, text or `err` out
- two questions the fetch asks while it works, answered by `places.c` under its mutex as
  `flag(&wk.stop)` and `flag(&wk.shown)` do today: is the request still needed, is a places widget
  shown

`places_fetch.c` must not touch `wk`, `cats` or `wiki`: the worker in `places.c` calls the fetch,
then writes the result into `wk` under the mutex and sets `done`, exactly as today. `put` is also
used by `start_next`; declare it in the header or replace that one use, whichever is smaller.

Rules for this ticket:

- No change in behaviour: the same requests, in the same order, under the same conditions, with
  the same log lines and texts. Code is moved, not rewritten; a function body changes only where
  the hand-over through the result needs it. No fault found on the way is fixed here: report it.
- Above all these stay exactly as they are: the position goes to a second server only while a
  places widget is shown; a request no longer needed is broken off; the position is rounded
  before it is sent; Wikipedia gets only a title.
- The build must pick up the new file wherever `places.c` is named or found (app image, test
  builds of `check.py`, the sanitize build).
- The fuzz target `tools/check/fuzz/places.c` includes `src/places.c`; it gets the one more
  `#include` its comment foresees, and must still reach the parsers. Its stand-ins and seeds stay.
- `docs/development/architecture.md`: the table of files with the new file and both line counts,
  and the sentences that say where the worker's flags and the servers live.
- No `CHANGELOG.md` line and no version bump: a user notices nothing.

## Acceptance criteria

- [x] `places.c` and `places_fetch.c` are each under 600 lines; `python3 tools/check.py` passes
      without `WARN rules` for them
- [x] `places_fetch.c` names neither `wk` nor `cats` nor `wiki`
- [x] `git diff main...` shows moved code: no changed condition, format string or constant in the
      moved functions (say in the Log where a body had to change and why)
- [x] `python3 tools/check.py sanitize` passes
- [x] `python3 tools/check.py fuzz 120 places` passes, and the number of inputs per second is in
      the range of a run on `main` before the change (name both numbers)
- [x] The touch cases for places pass (part of `check.py`)
- [x] `architecture.md` matches the files

## Verification

`python3 tools/check.py`, `python3 tools/check.py sanitize`, `python3 tools/check.py fuzz 120 places`
in the working tree. Write each run's whole output to a file and read the result lines and the exit
code; never pipe a check through `tail` or `head`. No other check may run on this machine at the
same time: they share docker image names (T-0107).

Not verifiable without the device and real servers: nothing new; the behaviour is the one of 0.7.7.

Run by the builder in the working tree on 2027-01-01, one at a time, whole output to a file:

- `python3 tools/check.py`: every step PASS, no `WARN rules`, exit 0; touch 71 of 71 cases; executable
  899 of 1010 KiB, peak memory 13824 of 16000 KiB.
- `python3 tools/check.py sanitize`: build, 17 pictures and 71 of 71 touch cases PASS, exit 0.
- `python3 tools/check.py fuzz 120 places`: PASS before the change (sources equal to `main`) with 1315029
  inputs (10959 per second), PASS after it with 1275983 (10633 per second), 3 % fewer.
- `python3 tools/check.py render` before and after: 17 pictures, `diff -r` finds no difference.
- Lines of the old `places.c` compared with the three new files: the only lines without a counterpart are the
  head comment, the two signatures that lost `static` (`put`, `by_rank`), the three `flag(...)` questions
  and the assignments to `wk` at the end of the map search.
- Fuzz target: its dictionary has the same 309 entries, except that the include line `"ptdl.h"` is now
  `"places_fetch.h"`. Coverage over the seeds (`/fuzz/places -runs=0 -print_coverage=1`) shows
  `places_fetch_map` (with `parse_places` inlined), `add`, `by_rank`, `http` and `places_fetch_article` run.

Not verified: no display, no Home Assistant, no request to a real server.

## Log

- 2027-01-01 ticket-builder: split done. `places.c` 337 lines, `places_fetch.c` 358, `places_fetch.h` 38;
  `ui_places.c` has 400 of 600. Function bodies that changed, all for the hand-over: `on_progress` asks
  `places_stop()` instead of `flag(&wk.stop)`; the map search is now `places_fetch_map()`, which asks
  `places_shown()` and `places_stop()` and fills a `places_result_t` instead of locking `wk`; the article
  is now `places_fetch_article()`, which returns the text and copies `err` out. `fetch_places()` and
  `fetch_wiki()` in `places.c` call them and write `wk` under the mutex as before. `flag()` moved from the
  helpers to the worker section.
- 2027-01-01 ticket-builder: beyond what the ticket names, forced by the line of the split: `by_rank` is
  also used by `demo_fill`, so it is declared in the header like `put`; `NSERVERS` sizes `wk.note`, so it is
  in the header. The dictionary of the fuzz target was built from `src/places.c` alone and would have lost
  the parsers' words and `json.dict`; `tools/check/fuzz/Dockerfile` now also reads `NAME_*.c`.
- 2027-01-01 planner-fable: planned. The maintainer wants the split before the search for the failed
  searches goes on (T-0108).
- 2027-01-01 planner-fable: draft written when T-0098 took the file over the limit.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0101
- 2027-01-01 ticket-builder: in_progress -> review. places.c split into places.c and places_fetch.c; check, sanitize, fuzz places pass
- 2027-01-01 wolkstein: finished ticket/T-0101 at f60c6d2f78f5bd855287f60f037a7c50384dc766
- 2027-01-01 planner-fable: review -> done

## Review

Independent, by the reviewer agent; the planner decided: accept.

- Compared by script with `places.c` on `main`: the moved functions and everything that stayed are
  identical apart from `static` dropped on `put` and `by_rank`; three bodies changed for the
  hand-over only (`on_progress`, the map search, the article). Loop over the servers, the question
  "shown" before a second server, the rounding, the request and what Wikipedia gets: unchanged.
- The result struct is filled on every path; all fields and `done` reach `wk` in one critical
  section as before; no new shared data; no leak or double free found by reading.
- The fuzz dictionary has the same 309 entries; the seeds reach the parsers.
- Run by the reviewer in the working tree: `check.py` exit 0 without WARN (17 pictures, touch 71 of
  71), `check.py sanitize` exit 0, `check.py fuzz 120 places` exit 0 (1382949 inputs).
- The planner read the hand-over and the server loop in the branch and found the same.
- Remarks, not blocking: the privacy rules stand only in the head of `places.c` while the sending
  code is now in `places_fetch.c` (a pointer goes in with T-0108, which edits that file next);
  `put`, `by_rank` and `job_t` are general names in a header; one long line in a head comment.
- Not verified by anyone: the device, real servers, a thread sanitizer run; that the pictures equal
  those of `main` is the builder's statement.

## Result

`places.c` has 337 lines, the new `places_fetch.c` 358 and `places_fetch.h` 38. `check.py` passes
without `WARN rules`. Nothing a user can notice changed, so there is no new version.
