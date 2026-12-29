---
id: T-0051
title: Power bank widget: choose the model, for the other devices of the ESPHome component
type: feature
state: draft
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: [T-0039]
context: []
commits: []
---

## Goal

Idea of the maintainer of 29 December 2026, after T-0039: the ESPHome component behind the AFERIY P280 widget (`ylianst/esp-fbot`) also serves other power stations (FOSSiBOT, SYDPOWER, AFERIY P210 and P310). The widget could become a power bank widget with a list of models in the editor, each with its full scales, the P280 among them. To be decided when written: whether the type `aferiy_p280` stays and gets a model field (layouts saved with it must keep working), where the scales of devices come from that nobody here has tried, and how the documentation marks them as untried. The maintainer on 29 December 2026: the list shows the other models greyed out and only the P280 can be chosen, until a model has been tried on a real device; so the scales of an untried device are not needed and nothing untried is promised. Depends on T-0039.

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] Power bank widget: choose the model, for the other devices of the ESPHome component

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

## Result

