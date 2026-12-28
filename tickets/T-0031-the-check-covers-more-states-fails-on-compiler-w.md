---
id: T-0031
title: The check covers more states, fails on compiler warnings and is named in the rules
type: chore
state: in_progress
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: [T-0027]
context: [tools/check.py, docs/development/building.md, docs/development/builder.md, docs/development/reviewer.md, CLAUDE.md, pi_touch_display_light/src/main.c, pi_touch_display_light/src/config.c, pi_touch_display_light/Dockerfile]
commits: []
---

## Goal

`tools/check.py` (T-0026) is the standard check, but its builder named gaps. Close them before `ui.c` is split (T-0028), because that split is proven by identical pictures and can only be as safe as the pictures are complete.

## Context

`tools/check.py render` writes five pictures from two layouts in `tools/check/layouts/`, with the clock fixed by libfaketime and without network. Not shown in any picture: the detail view of the places widget, a places category other than the first, a trip meter that is running or paused (it is always idle), the pending state of a switch, and a screen size other than 720x1280. The app has development aids for some of this, described in building.md: the environment variables `PTDL_DEMO_DETAIL` and `PTDL_TEST_CATEGORY` for places, `PTDL_TRIP_FILE` for the stored trip state (`config.c` loads it; the format is what the app saves), `--size`, and `--press` (T-0017), which in demo mode runs the click handler without a connection. The build step does not fail on compiler warnings, although building.md says none may be left. A widget type missing from the layouts is not noticed. builder.md, reviewer.md and `CLAUDE.md` still describe single checks instead of naming the command. Since T-0027 the check has a `budgets` step: `render()` returns the peak memory per picture, new cases must stay in that result, and a new case may exceed the peak limit of 16000 KiB (a larger screen, the places detail view). If one does, do not raise the limit: report the numbers. The Docker build prints about 1100 lines with `warning:` from `/lvgl/` (deprecation notices of its configuration); the warnings check has to tell the app's own sources apart by path.

## Scope

- More render cases, each a named picture: places detail view; a second places category; a trip meter running and one paused, with a price (through a prepared trip file; the running time must come out identical in two runs, which the fixed clock should give: verify it); one layout at another size, for example 800x480 landscape; a switch right after `--press` in demo mode if that shows the waiting state reproducibly, otherwise say why not and leave it out.
- A layout or case description may need more than the layout JSON (environment, extra options, a trip file): choose the simplest form, for example a small JSON next to each layout, and describe it in building.md.
- The render step fails when a widget type that `config.c` accepts appears in no layout. Take the list of types from the source instead of repeating it in the script, if that can be done robustly; otherwise keep one list in the script and say in building.md that it must follow.
- The build step fails on compiler warnings from the app's own sources (not from LVGL or other fetched code). If the Docker build output cannot be read reliably for this, stop and report.
- builder.md, reviewer.md and `CLAUDE.md` name `python3 tools/check.py` as the check to run before a ticket goes to review and at a review, in place of the single commands it covers.

Not in scope: comparing against pictures stored in the repository; anything in the app's code. If a case cannot be rendered without changing the app, leave it out and report it.

## Acceptance criteria

- [ ] `tools/check.py render` writes pictures for the places detail view, a second places category, a running and a paused trip meter and a second screen size
- [ ] Two consecutive render runs are byte-identical for all pictures
- [ ] The check fails when a widget type is in no layout, and when the app's sources produce a compiler warning (both shown by breaking it on purpose)
- [ ] builder.md, reviewer.md and CLAUDE.md name the command
- [ ] `python3 tools/check.py` passes on the current tree

## Verification

Run `python3 tools/check.py`, and `render` twice with a pause of more than a minute between the runs, comparing checksums. Look at each new picture: it must show the state it is named after. Break things on purpose in a scratch copy for the two new failures. You were given a working tree: build the test image under a tag of your own if you run next to other builders (see how `check.py` names its images).

## Device check

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py device T-0031 pending_

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 planner-fable: ready -> in_progress. Branch ticket/T-0031

## Result

