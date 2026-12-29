---
id: T-0044
title: One invalid entity id in the layout stops all values from arriving
type: bug
state: in_progress
tier: standard
created: 2026-12-29
updated: 2026-12-29
depends: []
context: [docs/PROJECT.md, docs/development/builder.md, docs/development/building.md, pi_touch_display_light/src/config.c, pi_touch_display_light/src/ha.c, pi_touch_display_light/web/editor.html, pi_touch_display_light/CHANGELOG.md, tools/mock_ha.py, tools/test_app.py]
commits: []
---

## Goal

A single mistyped entity id in the layout must not leave the whole panel without values, and a space typed or pasted around an id must not make it invalid.

## Context

Evidence, device, version 0.5.4, 29 December 2026. The maintainer entered an entity id with a space after it into the field `location` of a weather widget. The app log (other entity ids left out):

```
Home Assistant: connected (version ...), watching 11 entities
Home Assistant: request 2 failed: Entity ID sensor.place_name  is an invalid entity ID at 'entity_ids'. Got [..., 'sensor.place_name ', ...]
```

Request 2 is the one `subscribe_entities` command that carries every entity of the layout (`ha.c`, `command("subscribe_entities", &id_entities)`). Home Assistant refuses the whole command when one id in the list is not a valid entity id, so no entity gets a value. The log line does not say that this was the subscription or what follows from it.

How it is today:

- `config.c` copies `entity` and `location` of a widget and `entity` of a footer button as they are (`copy_str`).
- `entity_add` in `ha.c` takes any string.
- The editor (`web/editor.html`, `entityInput` and the `text` helper it uses) stores what was typed.
- `tools/mock_ha.py` accepts any id in `subscribe_entities` and silently leaves out what it does not know; it does not refuse the command as Home Assistant does.

Decisions of the planner:

1. `config.c` removes white space before and after `entity` and `location` when it reads a layout or the options.
2. `entity_add` in `ha.c` takes only ids of the form `domain.object_id`: one dot, both parts not empty, only `a`-`z`, `0`-`9` and `_`. Anything else is not added and gets one log line, `Layout: "<id>" is not a valid entity id, ignored`. An empty id gives no line. A widget with such an id shows what it shows for an entity that does not exist.
3. When Home Assistant answers the `subscribe_entities` command with an error, the log says so in words: `Home Assistant: the entity subscription was refused, no values will arrive: <message>`. Other failed requests keep the present line.
4. The editor removes white space before and after an entity id when the field is changed.
5. `tools/mock_ha.py` refuses a `subscribe_entities` command that contains an id not of that form, with an error result, as Home Assistant does, so that the check can catch this fault again.

## Scope

The five points; a test in `tools/test_app.py` or a layout of `tools/check.py`, whichever fits, that has one id with a space after it and one id that is invalid in another way, and shows that the other entities still get their values; changelog line and version 0.5.5 in `config.yaml` and `ptdl.h`. Show the fault first: with point 5 in place and before the fix, the new test must fail.

Not in scope: checking whether an entity exists; marking wrong ids in the editor (T-0033 is about marking wrong input); upper-case ids being folded to lower case.

## Acceptance criteria

- [ ] With point 5 only, the new test fails as the device did; with the fix it passes
- [ ] An id with white space around it works as the id without it
- [ ] An invalid id gives the one log line, and all other entities of the layout get their values
- [ ] A refused subscription is named as such in the log
- [ ] The editor stores entity ids without white space around them
- [ ] Changelog line; version 0.5.5 in `config.yaml` and `ptdl.h`
- [ ] `python3 tools/check.py` passes

## Verification

_To be filled in after the work._

## Device check

_To be written by the builder. Expected: an entity id entered with a space after it works; a wrong id leaves the other widgets alive._

## Log

- 2026-12-29 wolkstein: draft -> ready. Fault shown by the device log; specified by the planner
- 2026-12-29 wolkstein: ready -> in_progress. Branch ticket/T-0044

## Result
