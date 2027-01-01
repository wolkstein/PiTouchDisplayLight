---
id: T-0095
title: Places: nothing is sent once the widget is not shown (second map server, closed detail)
type: bug
state: done
tier: standard
review: independent
created: 2027-01-01
updated: 2027-01-01
depends: [T-0089]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md, pi_touch_display_light/src/places.c, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/DOCS.md]
commits: [6f911a6]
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

- [x] With the first of two servers not answering and the tab changed (or the display off) before its timeout, the second server receives nothing; after coming back the category is asked for again by itself and shows its list
- [x] With the widget shown all the time, the second server is still asked when the first fails
- [x] An article that waited when its detail was closed is not requested; opening the place again asks for it
- [x] Nothing stays on loading in any of these
- [x] `python3 tools/check.py` passes

## Verification

Runs with the harness against two local map servers, the first of which does not answer (the
harness may need that added, in a copy in the scratchpad), before and after the change, with the
requests each server received. Say what was run and how to repeat it.

Done by the builder (ticket-builder). All commands from the working tree.

**What was chosen**

- Second server: the main loop writes `wk.shown` (from `ptdl_ui_places_seen()`) under `wk.mu` in
  `ptdl_places_poll`; the worker reads it before every server but the first. The flag is at most
  one pass of the main loop old (`main.c` sleeps up to 100 ms): a first server that fails within that
  moment after the tab was changed is still followed by the second.
- Article: `start_next()` sends a waiting article only while a shown places widget has a detail with
  an article open (`ptdl_ui_places_article_shown`, new), instead of a call from `places_close`. So it
  also holds for a detail that goes with a rebuilt panel (save in the editor) or is replaced, and an
  article under way is not touched (nothing is looked at while a request runs).

**Harness** (outside the repository): `/home/wolke/ptdl-harness/places-t0095/`, a copy of
`places/` of T-0088 with more: the two built-in map servers, local (https, told apart by the Host
header, in a container with `--network none`), and the scenarios `second-*` and `wiki-*`. `second-*`
sets no `places_server`; the first built-in server answers its first request after 60 s, so the app
gives up after 45 s. Position `49.41,8.69`. `run.py` makes a throwaway certificate on first use, so
run one scenario alone before running several side by side. Old code is commit 3bc9468.

```
H=/home/wolke/ptdl-harness/places-t0095; O=$(mktemp -d)
git archive 3bc9468 pi_touch_display_light tools | tar -x -C $O
docker build -q --target build -t pi-touch-display-light:build $O/pi_touch_display_light
docker build -q -t ptdl-t0095:old $O/tools/check/touch
docker build -q --target build -t pi-touch-display-light:build pi_touch_display_light
docker build -q -t ptdl-t0095:new tools/check/touch
for v in old new; do for s in second-visible second-tab second-off second-back wiki-closed wiki-reopen wiki-underway wiki-rebuild; do
  echo "== $v $s"; python3 $H/run.py $PWD ptdl-t0095:$v $s | grep -E "request|answer|Places:|app exit|Finger: done|Finger: stopped"; done; done
docker rmi ptdl-t0095:old ptdl-t0095:new
```

Every run, old and new, ended with app exit code 0; the difference is in what the servers received
(seconds since the server started; "first"/"second" are the built-in servers):

| Scenario | Old code | New code |
|---|---|---|
| `second-visible`: shown all the time | first 1.5, second 45.5; list | first 1.2, second 45.2; list |
| `second-tab`: other tab at 0.9 s, back at 50 s | first 1.4, **second 45.4 while away**; list | first 0.6, **second nothing**; log "the next one is not asked"; after return first again at 53.7, list, no tap |
| `second-off`: the same with the display off | first 0.8, **second 44.8 while off** | first 1.5, **second nothing**; first again at 53.5, list, no tap |
| `second-back`: other tab at 0.9 s, back at 20 s | first 0.5, second 44.4 | first 0.7, second 44.7 (shown at that moment) |
| `wiki-closed`: article waits, "Back", never reopened | wiki `Beta` asked at 8.9 | **no wiki request** |
| `wiki-reopen`: the same, reopened after the map answer | wiki at 8.8, before it was reopened | wiki at 11.6, after it was reopened; text shown |
| `wiki-underway`: closed while under way, reopened after | one request (4.0), text shown | one request (3.6), text shown |
| `wiki-rebuild`: panel rebuilt while the article waits | wiki asked at 8.6 | **no wiki request** |

- Nothing stays on loading: the scripts end with `gone Loading places` / `see` of the list or text
  (`second-*`, `wiki-reopen`), or `gone Loading places` and the list (`wiki-closed`, `wiki-rebuild`);
  no map error is shown after return (`gone Map service`).
- `wiki-closed`, `wiki-rebuild` and `second-tab` also with `--valgrind` on the new code: exit 0.
- The scenarios of T-0088 on the new code (`queue`, `radius`, `scroll`, `replaced --valgrind`,
  `away-tab`, `away-off`, `away-wiki`): all exit 0, the same requests as recorded there, except that
  `replaced` no longer asks for the replaced place's waiting article, which is this ticket's rule.
  That scenario therefore no longer makes a late answer arrive for a replaced detail.
- `python3 tools/check.py`: every step PASS (touch 70 of 70). `python3 tools/check.py touch
  --valgrind`: 5 of 5.

**Not verified:** the real display (the finger's `off` only sets `ptdl_screen_off`), the real map
servers and Wikipedia (none was contacted), a layout with two places widgets, a first server that
fails other than by timeout (same code path). No case in the repository covers these rules: the demo
mode never waits.

## Functional test

_None: the paths need a map server that does not answer._

## Review

Independent review by the `ticket-reviewer` agent on 2027-01-01 of the first commit, with the ticket
and the change and without the planner's opinion. Verdict: accept. It ran `python3 tools/check.py`
(all PASS, touch 70 of 70), repeated the builder's eight runs old against new and confirmed his
table, and added three runs of its own that pass: a list that is there stays when a request is
skipped; a panel rebuilt while another tab is open; two categories waiting. It found the shared
data under the mutex throughout, nothing that loads for ever and no loop.

Its findings and what the planner decided:

1. Low: a skipped request is asked again at every return to the widget, not after ten minutes as
   `DOCS.md` said. That is what the ticket asks for; the text was made exact (second commit).
2. Low: the new sentence in `DOCS.md` promised more than the code does. Reworded (second commit).
3. Nit: line counts in `architecture.md`. Corrected (second commit).

What remains, named by the reviewer and now said in `DOCS.md`: a try that has passed the check
sends the position even if the tab changes in the seconds after; and the flag the worker reads is
up to one pass of the main loop old. The planner read both commits and accepts the ticket.

## Log

- 2027-01-01 planner-fable: written from findings 1 and 2 of the independent review of T-0088, taken
  out of T-0091 because they touch a promise on privacy.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 planner-fable: wording changed on the maintainer's remark: "shown" (tab open, display
  on) in place of "looked at".
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0095
- 2027-01-01 ticket-builder: in_progress -> review. no second map server once the widget is not shown; a closed detail's waiting article is not asked for
- 2027-01-01 ticket-builder: review -> in_progress. review: three text points
- 2027-01-01 ticket-builder: three text points from the independent review (the DOCS.md bullet on when requests are made, the line counts in architecture.md, this line); no code change.
- 2027-01-01 ticket-builder: in_progress -> review. text points from the independent review
- 2027-01-01 wolkstein: finished ticket/T-0095 at aa3ad3eee6ad3dadf66cb8d461062aad4fed01a7
- 2027-01-01 planner-fable: review -> done

## Result

The worker asks a further map server only while a places widget is shown (a flag set by the main
loop under the worker's mutex); a request left undone is asked again when the widget is shown,
without an error and without losing the list that was there. A waiting article is sent only while
its detail is open and shown. Shown with two local map servers and a local Wikipedia without
network, old code against new, by the builder and again by the reviewer (harness outside the
repository, `/home/wolke/ptdl-harness/places-t0095/`). No case in the repository covers it. Not
tried: the real servers and the real display.
