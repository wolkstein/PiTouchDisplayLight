---
id: T-0004
title: Energy widget, compact weather, button grid and widget sizes
type: feature
state: done
tier: standard
created: 2026-12-27
updated: 2026-12-28
depends: [T-0003]
context: []
commits: [38a6854]
---

## Goal

Show the energy of the camper (solar, shore power, battery, consumption) per day, week and month, a weather variant that leaves room for other widgets, and a fixed grid of buttons in the footer.

## Context

Energy values come from the sources of the Home Assistant energy dashboard (`energy/get_prefs`) and its long-term statistics (`recorder/statistics_during_period`, period day). The panel therefore needs energy sensors in kWh that are entered in the energy dashboard; it does no maths on power values itself.

## Scope

Widgets `energy` and `weather_compact`, option `footer_columns`, sizes full, half, third, quarter.

## Acceptance criteria

- [x] The energy widget shows today, 7 days and month per source, and a stacked chart of the last 7 days
- [x] The compact weather fits the top of a tab
- [x] The footer can be a grid with a fixed number of columns

## Verification

Sums checked against a mock server. Verified on the maintainer's device (Raspberry Pi 5 with 1 GB RAM, Home Assistant OS, Touch Display 2 in portrait) on 27 December 2026: the panel found six sources of the energy dashboard and showed them.

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.

## Result

Part of version 0.2.1.
