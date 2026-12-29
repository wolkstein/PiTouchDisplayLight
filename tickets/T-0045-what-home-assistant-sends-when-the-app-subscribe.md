---
id: T-0045
title: What Home Assistant sends when the app subscribes with an empty entity list
type: investigation
state: draft
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: [docs/PROJECT.md, pi_touch_display_light/src/ha.c, tools/mock_ha.py]
commits: []
---

## Goal

Find out whether a layout without any entity makes Home Assistant send the states of all its entities to the panel, and stop that if it does.

## Context

The app sends one `subscribe_entities` command with the ids of the layout (`ha.c`). A layout with only an energy widget, or since T-0044 one whose ids are all invalid, sends an empty list. The builder of T-0044 remembered that Home Assistant treats an empty list as "all entities"; nobody has checked it. If true, the panel would receive and parse every state change of the installation: against rule 2 (little CPU time) and needless on a device with 1 GB.

## Scope

First the evidence: Home Assistant's source for `subscribe_entities`, or a try against a real Home Assistant with a layout of one energy widget, counting the messages. If it is so: do not send the command when the list is empty, and make the mock behave like Home Assistant. Not in scope: anything else about the subscription.

## Acceptance criteria

- [ ] The behaviour of Home Assistant with an empty list is shown by evidence and written into this ticket
- [ ] If it sends everything: the app no longer subscribes with an empty list, and a test shows it

## Verification

_To be filled in after the work._

## Log

## Result
