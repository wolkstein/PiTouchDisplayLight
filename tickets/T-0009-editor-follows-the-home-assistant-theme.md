---
id: T-0009
title: Editor follows the Home Assistant theme
type: feature
state: done
tier: small
created: 2026-12-27
updated: 2026-12-28
depends: [T-0008]
context: []
commits: [877bd12]
---

## Goal

The editor was dark while the maintainer uses the light theme of Home Assistant; it looked foreign.

## Context

The editor runs in an iframe of the same origin, so it can read the CSS variables of the parent page.

## Scope

Colours and font are taken from the parent page and refreshed every few seconds; `prefers-color-scheme` is the fallback.

## Acceptance criteria

- [x] The editor uses the colours and the font of the active Home Assistant theme

## Verification

Checked with a same-origin test page. Verified on the maintainer's device (Raspberry Pi 5 with 1 GB RAM, Home Assistant OS, Touch Display 2 in portrait): confirmed with the light theme.

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.

## Result

Version 0.3.1.
