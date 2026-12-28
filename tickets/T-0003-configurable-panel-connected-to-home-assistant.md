---
id: T-0003
title: Configurable panel connected to Home Assistant
type: feature
state: done
tier: complex
created: 2026-12-27
updated: 2026-12-28
depends: [T-0001]
context: []
commits: [88619bc]
---

## Goal

Replace the test screen by the actual panel: tabs with widgets and a footer of buttons that is always visible, fed live by Home Assistant.

## Context

The app talks to Home Assistant through the Supervisor proxy `ws://supervisor/core/websocket` with `SUPERVISOR_TOKEN`: auth, `get_config` for the time zone, `subscribe_entities`, `weather/subscribe_forecast`, `call_service`. The WebSocket client is our own minimal one (`ws.c`). Text is rendered with DejaVu Sans and Material Design Icons through TinyTTF.

## Scope

Widgets weather, gauge with coloured zones and needle, bar, value, switch; footer buttons; layout from the app options. The hardware test stays available as the option `hardware_test`.

## Acceptance criteria

- [x] Tabs and widgets are built from the options
- [x] States follow Home Assistant live
- [x] A tap on a button calls the matching service
- [x] The weather widget shows current weather, hourly and daily forecast

## Verification

Tested against a mock Home Assistant server (handshake, auth, fragmented frames, a 70 kB message, diff updates, forecasts). Verified on the maintainer's device (Raspberry Pi 5 with 1 GB RAM, Home Assistant OS, Touch Display 2 in portrait): connection, time zone, weather with forecast, gauge and switches work.

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.

## Result

Version 0.2.0. A bug found on the way: `now - last_rx_ms` underflowed because `now` was read before the poll, which dropped the connection at once.
