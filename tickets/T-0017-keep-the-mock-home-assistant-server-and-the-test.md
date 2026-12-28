---
id: T-0017
title: Keep the mock Home Assistant server and the test scripts in the repository
type: chore
state: ready
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [pi_touch_display_light/src/ha.c, pi_touch_display_light/src/ws.c, docs/development/architecture.md, docs/development/building.md]
commits: []
---

## Goal

Everything up to version 0.5.2 was tested with a mock Home Assistant WebSocket server and small scripts that lived in a temporary folder and are lost. Tests must be repeatable by any contributor and by build agents.

## Context

The mock spoke the parts of the WebSocket API the app uses: auth, `get_config`, `subscribe_entities` with compressed diffs, `weather/subscribe_forecast`, `energy/get_prefs`, `recorder/statistics_during_period`, `get_states`, `call_service`, ping. The app can be pointed at it with the environment variables `PTDL_HA_HOST` and `PTDL_HA_PORT`; `--snapshot` renders into a PNG without a display. See `docs/development/building.md` for the commands.

## Scope

A mock server under `tools/` using only the Python standard library, a script that runs the app against it in the container and compares what can be compared, and a short description in the development docs. No CI job yet.

## Acceptance criteria

- [ ] A documented command starts the mock server
- [ ] A documented command runs the app against it and reports pass or fail for connection, entity updates and a service call
- [ ] It works with the standard library only

## Verification

Run it locally with Docker.

## Log


## Result


