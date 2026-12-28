---
id: T-0014
title: Places widget: what is around the current position
type: feature
state: done
tier: complex
created: 2026-12-28
updated: 2026-12-28
depends: [T-0003]
context: []
commits: [1f4e286, 7da3dff, bc0a14e]
device_check: pending
---

## Goal

On the road, show what is nearby without advertising: sights, food, camping (sites, dump stations, water), supplies, culture, medical help, repair.

## Context

Data comes from OpenStreetMap through Overpass servers. The main instance overpass-api.de discourages use by apps, so the app uses overpass.private.coffee and ovp.dresel.systems, whose terms allow it, and falls back from one to the other. The position in the request is rounded to about one kilometre; distances are computed on the device. Wikipedia is only asked for the article a place names, never with a position. This is the only part of the app that uses the internet (`places.c`, libcurl, one worker thread).

## Scope

Seven categories in two rows, selectable radius, list by distance with direction, detail view with address, opening hours, phone, website and Wikipedia introduction. Medical help starts with 112 and, in Germany, 116 117. Requests only while the widget is visible.

## Acceptance criteria

- [x] Places of each category are listed by distance
- [x] Details and the Wikipedia introduction open on tap
- [x] The fallback to the second server works
- [x] The emergency number is shown also without internet
- [x] What is sent where is documented

## Verification

Tested against the real services with a neutral test position (categories sights, food, camping, help, repair; Wikipedia text; server fallback; country detection). Verified on the maintainer's device (Raspberry Pi 5 with 1 GB RAM, Home Assistant OS, Touch Display 2 in portrait): the list works and is found useful. Memory use on the device was not measured.

## Device check

- [ ] Measure the memory use of the app while the places widget shows a list and a detail view.

## Log

- 2026-12-28 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.
- 2026-12-28 planner-fable: device check pending -> pending. Memory of the places widget seen in the night run of 28 December: about 5 to 7 MB while lists are held, released again; the detail view was not looked at separately

## Result

Versions 0.5.0, 0.5.1, 0.5.2. Advice lines of countries other than Germany were looked up but could not be verified, see T-0018.
