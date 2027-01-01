---
id: T-0090
title: A layout without an entity may subscribe to every entity of Home Assistant
type: bug
state: draft
tier: small
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [pi_touch_display_light/src/ha.c, tools/mock_ha.py]
commits: []
---

## Goal

A layout whose only widget is `energy` names no entity. `subscribe_all` in `ha.c` then sends
`subscribe_entities` with an empty list `entity_ids`. As the reader of T-0082 remembers Home
Assistant's source, an empty list means all entities: the first answer holds every state with all
attributes, and every change of anything is sent and parsed and thrown away. On a host with
little memory that is load for nothing.

## Context

Traced on the app's side. Not shown on Home Assistant's side: to be checked against its source
(`handle_subscribe_entities` in `homeassistant/components/websocket_api/commands.py`) or by a try
on the device before this ticket becomes ready. `tools/mock_ha.py` answers an empty list with
nothing, so the check cannot show it. The default layout is not affected (it has a weather widget).

## Scope

To be written when the other side is checked. Thinkable: do not subscribe when there is no entity.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Functional test

_None yet._

## Log

- 2027-01-01 planner-fable: written from a finding of T-0082; the planner read the named lines and found them as described.

## Result
