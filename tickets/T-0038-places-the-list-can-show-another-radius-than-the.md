---
id: T-0038
title: Places: the list can show another radius than the button says
type: bug
state: dropped
tier: standard
created: 2026-12-28
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/building.md, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/places.c, pi_touch_display_light/CHANGELOG.md]
commits: []
---

## Goal

Reported by the maintainer on 28 December 2026, from the device: after tapping the radius button of the places widget several times, the button says one radius (for example 2 km) while the list shows the places of another (50 km). Tapping on, until a new request has loaded, brings them together again. The list must always belong to the radius and category the widget shows, or say that it is loading.

## Context

Suspected cause, found by the planner by reading the code, not yet shown by a run:

- `places_radius` in `ui_places.c` sets `pl_radius[pl_cat]` to the next step, redraws (the button now shows the new radius) and calls `places_check(w, true)`.
- `places_check` returns at once while the category is `PTDL_PL_LOADING`. A tap during a running request therefore changes the button but asks for nothing.
- When the running request finishes, `ptdl_places_poll` in `places.c` finds it current (the category's `radius_km` is still the old one) and the list of the old radius is shown under the new label.
- Nothing asks again until the next tap; without a tap `places_check` waits up to ten minutes (`t_try`).

`places.c` is already built for being overtaken: `ptdl_places_request` records the newest position and radius in the category, `start` keeps one waiting job (`next_job`), and a finished job that is no longer current is dropped. So the request side can take a new request while one is running; the early return in `places_check` keeps it from getting one. Check the same for a change of category while loading (`places_chip`) and for the status line: it should say that it is loading the radius the button shows.

The maintainer also wondered whether entries drop out wrongly. The list keeps the nearest 60 of a result (notable places first); with a list of the wrong radius that looks like missing or surplus entries. Check that this is the whole explanation.

Follow the debugging rules of `docs/development/workflow.md`: show the cause before changing anything. The option `places_server` points the widget at any server, so a small local HTTP server that answers slowly with a fixed Overpass-style JSON can stand in for the map server (the app sends the query by HTTP POST or GET: read `places.c`). What is missing is a way to tap the radius button without a display: `--press` reaches only switches. If the cause cannot be shown without such an aid, stop and report what is needed; a small test aid in snapshot mode, like `--press`, is an acceptable proposal. Never use a real position in a test; `docs/development/building.md` names the neutral one.

## Scope

- Show the cause by a run, or report why it cannot be shown.
- Fix it so that a tap on the radius button or a category always leads to the list of what is shown: a running request is overtaken, not waited for.
- While the shown radius has no list yet, the widget shows that it is loading and not the list of another radius.
- Version 0.5.4 with a changelog line (three places for the version).

Not in scope: the rules for automatic refetching, the limit of 60 places, the servers.

## Acceptance criteria

- [ ] The cause is shown by a run, and the same run passes after the fix
- [ ] Tapping the radius several times in quick succession ends with the list of the radius shown
- [ ] `python3 tools/check.py` passes without raising a limit
- [ ] Version 0.5.4 with a changelog entry

## Verification

The run that shows the cause before and its absence after; `python3 tools/check.py`. On the device this is confirmed by the maintainer: add a Functional test item (tap the radius quickly several times while the list loads; button and list agree at the end).

## Functional test

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py test T-0038 pending_

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2027-01-01 planner-fable: ready -> dropped

## Result

Dropped: fixed by T-0088 (commit 8817641), scope 4. A radius changed while its category loads is
asked for once the running request has ended. Shown there against a slow local server: the old
code sent only the first radius, the new one also the second and shows its list. The check on the
device is the third functional test item of T-0088.
