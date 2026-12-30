---
id: T-0054
title: The editor says when a widget is not saved, and the power bank widget names what to choose
type: feature
state: draft
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: []
commits: []
---

## Goal

On 29 December 2026 the maintainer added an `aferiy_p280` widget in the editor and saw nothing on the display. The cause, found by the maintainer on 30 December: no entity was chosen, in the belief that none is needed by default, and the editor saved the layout without that widget and without saying so. The app was not at fault; with the entity chosen the widget works. Two things remain:

1. The editor drops every widget without an entity when it saves (the filter in its save function keeps only `energy`, `places` and widgets with an entity) and says nothing. It should say which widget was left out and why, or mark the empty field before saving. See also T-0033 (marking wrong colours and zones before saving).
2. The field is labelled "Battery level of the power bank". The maintainer read it as "choose the first battery", which suggests that a second battery would be a second widget. That is wrong: an expansion battery belongs to the same power bank and is found by the widget on its own when the integration reports it as connected; a second widget is for a second main unit. The label, the note below the fields and `DOCS.md` should say that the chosen entity stands for the whole power bank and that expansion batteries are shown automatically.

To be written out by the planner: the exact texts, and how the editor reports a widget it does not save.

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] The power bank widget shows nothing on the device

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

## Result

