---
id: T-0014
title: Places widget: what is around the current position
type: feature
state: done
tier: complex
created: 2026-12-28
updated: 2026-12-30
depends: [T-0003]
context: []
commits: [1f4e286, 7da3dff, bc0a14e]
functional_test: confirmed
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

## Functional test

- [x] Measure the memory use of the app while the places widget shows a list and a detail view.

## Log

- 2026-12-28 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.
- 2026-12-28 planner-fable: functional test pending -> pending. Memory of the places widget seen in the night run of 28 December: about 5 to 7 MB while lists are held, released again; the detail view was not looked at separately
- 2026-12-30 planner-fable: Planner, 30 December 2026, from the app log of the device (version 0.6.0): with the display off the heartbeat reported 9.4 to 9.8 MB RSS for ten hours. After the display came on and the places widget made its first request (60 results), the next heartbeats reported 14.6, 14.8 and 14.3 MB, the last one after the display was off again. So the first request of the places widget costs about 5 MB that are not given back, as D-021 expected for TLS. One observation; a list was shown, whether a detail view was open is not known. The functional test item stays open for the maintainer to decide whether this is the measurement meant
- 2026-12-30 maintainer: functional test, ticked item(s) 1. ticked on GitHub
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

Versions 0.5.0, 0.5.1, 0.5.2. Advice lines of countries other than Germany were looked up but could not be verified, see T-0018.
