---
id: T-0002
title: Log why the app stops and show a sign of life
type: feature
state: done
tier: small
created: 2026-12-27
updated: 2026-12-28
depends: [T-0001]
context: []
commits: [b58cd59, ef2bb5f]
---

## Goal

Version 0.1.0 once ended without a single line in the log. The log must say why the app stops, and show regularly that it is alive.

## Context

Home Assistant shows the app's stdout as its log. The log is lossy around restarts.

## Scope

Signal handlers, start-up lines, a heartbeat line every minute.

## Acceptance criteria

- [x] A fatal signal is named in the log
- [x] A stop request is logged with the uptime
- [x] A heartbeat line with uptime and memory appears every minute

## Verification

Verified on the maintainer's device (Raspberry Pi 5 with 1 GB RAM, Home Assistant OS, Touch Display 2 in portrait): the lines appear. The cause of the original silent exit was not found.

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.

## Result

Version 0.1.1, then 0.1.2: the heartbeat showed the uptime of the host, because the LVGL DRM driver installs its own tick. The app now measures its uptime with its own clock (`ptdl_uptime_ms`).
