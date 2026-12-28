---
id: T-0008
title: Layout editor in the Home Assistant sidebar
type: feature
state: done
tier: complex
created: 2026-12-27
updated: 2026-12-28
depends: [T-0003]
context: []
commits: [e7d7da5]
---

## Goal

Editing the layout as YAML in the app options was a workflow obstacle. The schema of app options has no entity selector, so the app brings its own editor with entity suggestions.

## Context

Served through Home Assistant ingress by a minimal HTTP server in the app (`web.c`, port 8099, only the ingress peer 172.30.32.2 is accepted). The page is one file of plain JavaScript (`web/editor.html`). The layout is stored in `/data/panel.json`; the app options remain the starting point.

## Scope

Tabs, widgets and footer can be edited; entities are suggested by type; saving rebuilds the panel without a restart.

## Acceptance criteria

- [x] The editor opens from the sidebar
- [x] Entities of Home Assistant are suggested, filtered by widget type
- [x] Saving stores the layout and the panel shows it at once
- [x] Requests from other peers are refused

## Verification

API tested locally (page, config, bad and good POST, status, 403 for a foreign peer), script checked with `node --check`. Verified on the maintainer's device (Raspberry Pi 5 with 1 GB RAM, Home Assistant OS, Touch Display 2 in portrait): used to build the real layout.

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.

## Result

Version 0.3.0. Repeated saving was stress-tested and run under valgrind without findings.
