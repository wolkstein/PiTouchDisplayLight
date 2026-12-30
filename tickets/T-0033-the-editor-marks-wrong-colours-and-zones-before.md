---
id: T-0033
title: The editor marks wrong colours and zones before saving
type: feature
state: draft
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: []
context: []
commits: []
---

## Goal

A typing mistake in a colour or in the zones of a gauge or bar is accepted by the editor without a word; the app then logs `Options: unknown colour "..."` and draws the widget in a default colour. The maintainer tried this on purpose on 28 December 2026 (a misspelt colour name, and zones with a missing comma): the app started and showed the widgets, with wrong bar colours. The user should see the mistake where it is made: in the form, before saving.

## Context

To be completed by the planner before this becomes ready: how `config.c` parses colours and zones (the accepted names and forms), how `web/editor.html` builds its fields, and whether the list of colour names can come from the app through the editor API instead of being repeated in the page.

The maintainer's wish: a field with a wrong entry gets a red, noticeable background; correcting mistakes automatically was mentioned as an alternative. The planner's view: mark, do not guess; where the set of values is closed (colour names), offer them for choosing so that a mistake cannot be typed.

## Scope

Not written yet.

Not in scope: changing what the app accepts.

## Acceptance criteria

- [ ] _An observable result_

## Verification

_How it is checked: commands, what to look at. After the work: what was actually run and what
could not be verified (for example anything that needs the real display)._

## Functional test

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py test T-0033 pending_

## Log

## Result

