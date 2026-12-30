---
id: T-0044
title: One invalid entity id in the layout stops all values from arriving
type: bug
state: done
tier: standard
created: 2026-12-29
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/builder.md, docs/development/building.md, pi_touch_display_light/src/config.c, pi_touch_display_light/src/ha.c, pi_touch_display_light/web/editor.html, pi_touch_display_light/CHANGELOG.md, tools/mock_ha.py, tools/test_app.py]
commits: [e8b2f82]
functional_test: confirmed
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
2. `entity_add` in `ha.c` takes only ids that Home Assistant accepts (`VALID_ENTITY_ID` in `homeassistant/core.py`, read by the builder on 29 December 2026): one dot, both parts not empty, only `a`-`z`, `0`-`9` and `_`, neither part begins or ends with `_`, and the domain holds no `__`. Corrected after the builder's report: the first wording was looser than Home Assistant, so a stray underscore would still have stopped all values. The same rule goes into the mock (point 5). An id used by two widgets may be logged once per use. Anything else is not added and gets one log line, `Layout: "<id>" is not a valid entity id, ignored`. An empty id gives no line. A widget with such an id shows what it shows for an entity that does not exist.
3. When Home Assistant answers the `subscribe_entities` command with an error, the log says so in words: `Home Assistant: the entity subscription was refused, no values will arrive: <message>`. Other failed requests keep the present line.
4. The editor removes white space before and after an entity id when the field is changed.
5. `tools/mock_ha.py` refuses a `subscribe_entities` command that contains an id not of that form, with an error result, as Home Assistant does, so that the check can catch this fault again.

## Scope

The five points; a test in `tools/test_app.py` or a layout of `tools/check.py`, whichever fits, that has one id with a space after it and one id that is invalid in another way, and shows that the other entities still get their values; changelog line and version 0.5.5 in `config.yaml` and `ptdl.h`. Show the fault first: with point 5 in place and before the fix, the new test must fail.

Not in scope: checking whether an entity exists; marking wrong ids in the editor (T-0033 is about marking wrong input); upper-case ids being folded to lower case.

## Acceptance criteria

- [x] With point 5 only, the new test fails as the device did; with the fix it passes
- [x] An id with white space around it works as the id without it
- [x] An invalid id gives the one log line, and all other entities of the layout get their values
- [x] A refused subscription is named as such in the log
- [x] The editor stores entity ids without white space around them
- [x] Changelog line; version 0.5.5 in `config.yaml` and `ptdl.h`
- [x] `python3 tools/check.py` passes

## Verification

Run in the working tree on an x86 host.

- Fault shown first: with only the mock (point 5) and the new test changed, `python3 tools/test_app.py`
  failed. The log had `request 2 failed: Entity ID sensor.mock_place  is an invalid entity ID at
  'entity_ids'`, no entity got a state, and connection, entity updates, service call, invalid entity
  ids and refused subscription were FAIL.
- With the fix, `python3 tools/test_app.py --verbose`: all six PASS. Three padded ids (one of them
  `location`) got their values; nine invalid ids each gave their one line.
- Refused subscription: the log of a run with the mock refusing has `Home Assistant: the entity
  subscription was refused, no values will arrive: the mock was told to refuse the subscription`.
- `valid_id` of `ha.c`, compiled alone, agreed with the regex of Home Assistant on 41845 generated
  ids (1098 of them valid).
- Editor: `entityInput` and the functions it uses, run in Node with a stub page, stored `sensor.a`
  for `"sensor.a "` and `"  sensor.a\t"`, and nothing for spaces only. Not tried in a browser.
- `python3 tools/check.py`: all steps PASS. The 13 pictures are byte-identical to those from before.
- A picture of a layout with ignored ids (weather, gauge, bar, footer button visible; the others
  below the fold) was looked at: they show what a non-existent entity shows.

Notes:

- Home Assistant's regex refuses `__` anywhere in the id, not only in the domain: the lookahead
  spans the whole id. The builder's first report, and so the wording of decision 2, said domain
  only. The first sentence of decision 2 (only ids that Home Assistant accepts) was followed.
- `ui_weather.c` changed by one line, so that the sub line of a weather widget with an ignored id
  names it, as it does for an entity that does not exist.
- The editor trims when a field is changed. A padded id already stored stays in the layout file
  until its field is edited; the panel trims it when reading.
- The rule was read from the `dev` branch of Home Assistant, not from the version on the device.

## Functional test

- [x] An entity id entered with a space after it (for example in `location`) works
- [x] A wrong id (for example with a trailing `_`) leaves the other widgets alive, and the log names it
- [x] In the editor in Home Assistant, a space around an id disappears when the field is left

## Log

- 2026-12-29 wolkstein: draft -> ready. Fault shown by the device log; specified by the planner
- 2026-12-29 wolkstein: ready -> in_progress. Branch ticket/T-0044
- 2026-12-29 ticket-builder: in_progress -> blocked. BLOCKED: Decision 2 is looser than Home Assistant. homeassistant/core.py (dev branch) also refuses a leading or trailing underscore in either part and '__' before the dot, so for example 'sensor.place_name_' would pass the app's filter and Home Assistant would still refuse the whole subscription, against the goal of the ticket. Point 5 ('as Home Assistant does') has the same gap. Tried: read the code, fetched the rule from the core source, compared both rules on sample ids; no code changed. Need: a decision whether decisions 2 and 5 use the rule of Home Assistant (proposed) or stay as written with the gap accepted.
- 2026-12-29 planner-fable: blocked -> in_progress. Decision A: use Home Assistant's own rule in points 2 and 5; one log line per use is fine. The ticket was too loose, the builder was right
- 2026-12-29 ticket-builder: functional test none -> pending
- 2026-12-29 ticket-builder: in_progress -> review. Ids are trimmed, checked by Home Assistant's rule and a refused subscription is named; 0.5.5
- 2026-12-29 wolkstein: finished ticket/T-0044 at 040ea36fc38d804280073aade5be900d11d59096
- 2026-12-29 planner-fable: review -> done. Reviewed by the planner, see Result
- 2026-12-30 maintainer: functional test, ticked item(s) 1, 2, 3. ticked on GitHub
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

Version 0.5.5. `config.c` trims `entity` and `location`; `entity_add` in `ha.c` takes only ids that match Home Assistant's `VALID_ENTITY_ID` and logs the others; a refused entity subscription is named in the log; the editor trims entity ids when a field changes; `tools/mock_ha.py` refuses bad ids, and `tools/test_app.py` covers padded ids, invalid ids and a refused subscription. The test failed before the fix in the way the device did.

The ticket's first rule for a valid id was looser than Home Assistant's; the builder stopped and reported, and the rule was corrected (`__` is refused anywhere in the id, as Home Assistant's expression does, not only in the domain as decision 2 says).

Review by the planner: the change was read in full; `python3 tools/check.py` passed in the working tree; in addition every widget type was rendered with invalid ids for `entity` and `location`, with a press on an ignored switch, and nothing crashed. One line in `ui_weather.c` lies outside the ticket's context list and is accepted: the weather widget names an ignored id as it names an entity that does not exist. On the device the maintainer removed the space by hand on 29 December 2026 and all widgets had values again, which fits the cause.

Not verified: the rule against Home Assistant 2026.12.3 itself (it was read from the development branch), the editor in a browser, and the device, see Functional test. A layout whose ids are all invalid subscribes with an empty list: T-0045.
