---
id: T-0050
title: A check that taps every widget under valgrind while the layout is reloaded
type: chore
state: draft
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: []
commits: []
---

## Goal

No check runs the tap handlers and timer callbacks of the trip meter and of places, nor a reload of the layout while a switch waits for its state. The builder of T-0032 covered this once with a throwaway build: a timer sent click, short click, long press, repeat and release events to every clickable object while the layout was saved through the editor API every few seconds, under valgrind, once with `--demo` and once with the mock Home Assistant (0 errors, every handler ran). Make that a repeatable step: a development option of the app or a test build, and a step of `tools/check.py` or a separate command if it is too slow for every run. To be decided when written: what it may cost in the executable (rule 1: nothing in the release build if possible) and how long it may take.

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] A check that taps every widget under valgrind while the layout is reloaded

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

## Result

