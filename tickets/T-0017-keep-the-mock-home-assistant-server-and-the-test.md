---
id: T-0017
title: Keep the mock Home Assistant server and the test scripts in the repository
type: chore
state: done
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [pi_touch_display_light/src/ha.c, pi_touch_display_light/src/ws.c, pi_touch_display_light/src/main.c, pi_touch_display_light/src/ui.c, docs/PROJECT.md, docs/development/architecture.md, docs/development/building.md]
commits: [2710351]
---

## Goal

Everything up to version 0.5.2 was tested with a mock Home Assistant WebSocket server and small scripts that lived in a temporary folder and are lost. Tests must be repeatable by any contributor and by build agents.

## Context

The mock spoke the parts of the WebSocket API the app uses: auth, `get_config`, `subscribe_entities` with compressed diffs, `weather/subscribe_forecast`, `energy/get_prefs`, `recorder/statistics_during_period`, `get_states`, `call_service`, ping. The app can be pointed at it with the environment variables `PTDL_HA_HOST` and `PTDL_HA_PORT`; `--snapshot` renders into a PNG without a display. See `docs/development/building.md` for the commands.

Added by the planner after the builder's report of 28 December 2026: without a display nothing
can press a button, and the app does not say which states it holds. Both are needed to test a
service call and entity updates, so the app gets two test aids that exist only in snapshot
mode (`run_snapshot` in `main.c`); nothing changes in the DRM path, and no user can notice
them, so there is no version bump and no changelog line.

- `--press ENTITY_ID`: after the panel is built and the connection is online (or after the
  demo data is set), send a click event to the widget of that entity, so that the real click
  handler runs with all its guards. Do it by entity, not by screen coordinates, so that the
  test does not depend on the layout. A small function in the common part of `ui.c`
  (`ptdl_ui_press`) that finds the widget and sends `LV_EVENT_CLICKED` to the object that
  carries the handler is the intended way; in `ui.c` read the sections "switch" and "common".
- `--states`: at the end of a snapshot run, print one line per known entity,
  `State: entity_id = state`. The test compares these lines with what the mock server sent.

Pictures are not compared in this ticket; fixing the clock for comparable renders belongs to
T-0026.

## Scope

The two test aids described above, in `main.c` and `ui.c`. A mock server under `tools/` using only the Python standard library, a script that runs the app against it in the container and compares what can be compared, and a short description in the development docs. No CI job yet.

## Acceptance criteria

- [x] A documented command starts the mock server
- [x] A documented command runs the app against it and reports pass or fail for connection, entity updates and a service call
- [x] It works with the standard library only
- [x] The two test options exist only in snapshot mode and add nothing to the DRM path

## Verification

Run it locally with Docker.

Run on 28 December 2026 on amd64 (WSL2, Docker 29.10.2, Python 3.12.3):

- Image build succeeded; no compiler warnings from `src/`.
- `python3 tools/test_app.py`: PASS for connection, entity updates, service call, forecast and energy requests; exit code 0.
- The test fails when it should: wrong token (all four FAIL), mock ignoring `call_service` (service call FAIL), mock not delivering diffs (entity updates and service call FAIL), `--press` of an unknown entity (app exit code 1).
- `python3 tools/mock_ha.py` on its own, app with `--run 40 --press button.mock_horn`: the mock received `button.press` and a ping, `/api/entities` listed its six entities.
- `--press` or `--states` without `--snapshot`: usage, exit code 2. With `--demo`, `--press` sends the click and the handler does nothing (no connection).

Not verified: Python older than 3.12, Docker Desktop or a native Linux host, the arm64 image.

No functional test: the DRM path is not changed (it only never calls the new function, which is compiled into the binary).

## Log

- 2026-12-28 ticket-builder: ready -> in_progress
- 2026-12-28 ticket-builder: in_progress -> blocked. BLOCKED: Criterion 2 (pass/fail for a service call) cannot be met within the scope: the only caller of ptdl_ha_activate is switch_clicked (ui.c:548, LV_EVENT_CLICKED); --snapshot creates no input device (only lv_evdev_create in run_drm, main.c:232), main.c has no option or env var and web.c no endpoint to trigger it. Tried: searched src/ and web/ for callers and injected input; no code written. Need: a decision to allow an app change and main.c in context (and ui.c sections switch + common if needed). Proposal: a --tap X,Y option for snapshot mode using a virtual LVGL pointer, so the real click handler runs; alternative: env var PTDL_TEST_ACTIVATE=entity_id (smaller, skips the UI).
- 2026-12-28 planner-fable: Decision on the builder's report: the ticket lacked a way to trigger a service call and to observe entity states. Added two snapshot-only test aids to context and scope (--press by entity, --states); picture comparison is left to T-0026.
- 2026-12-28 planner-fable: blocked -> ready. Ticket corrected, see the entry above
- 2026-12-28 ticket-builder: ready -> in_progress
- 2026-12-28 ticket-builder: in_progress -> review. Mock server, test script and docs added; --press and --states in snapshot mode. Test passes locally; see Verification.
- 2026-12-28 planner-fable: review -> done. Review passed

## Result

The mock server and the test are in `tools/`. Reviewed by the planner: the C diff read line by line (the display path only gains two refused options), `python3 tools/test_app.py` run with four PASS. The ticket was blocked once because it gave no way to trigger a service call without a display; the planner added the two test aids. Running the test in CI is part of T-0026.
