---
id: T-0053
title: The demo places show German words in the English panel
type: bug
state: draft
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: []
commits: []
---

## Goal

Noticed by the builder of T-0052 (29 December 2026): the demo data of the places widget in `pi_touch_display_light/src/places.c` (the function that fills the demo list) holds the German words "kostenpflichtig" and "kostenlos", so the English picture of the places tab, now shown in `README.md`, has German words in it. Real data goes through the translation further up in the same file; from the code this concerns the demo only, which was not tried. Let the demo data follow the language, then run `python3 tools/check.py pictures` and commit the new picture. The pictures of the check change by this; say which.

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] The demo places show German words in the English panel

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

## Result

