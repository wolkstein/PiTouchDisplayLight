---
id: T-0035
title: Places and large weather widget do not fit a landscape screen of 800x480
type: bug
state: draft
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: [T-0028]
context: []
commits: []
---

## Goal

The check of T-0031 renders one layout at 800x480 landscape, and two pictures show defects: in the places widget the list gets no height, and the status line and the OpenStreetMap attribution are drawn over each other (`landscape-tab3`); the large weather widget is cut off and puts the temperature above the clock (`landscape-tab0`). The panel was written for 720x1280 portrait, but the README invites other displays. Make both widgets usable on a low landscape screen, or say clearly in the documentation which sizes are supported.

## Context

To be completed by the planner after T-0028, when the widgets have their own files: how the places widget derives its list height from the page height, and how the large weather widget is laid out. The demo detail view also shows one Wikipedia text for every place, which looks wrong in `places-detail` but is only demo data; decide then whether to fix it along the way.

## Scope

Not written yet. The landscape pictures change with this fix; that is intended and is said in the commit.

## Acceptance criteria

- [ ] _An observable result_

## Verification

_How it is checked: commands, what to look at. After the work: what was actually run and what
could not be verified (for example anything that needs the real display)._

## Functional test

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py test T-0035 pending_

## Log

## Result

