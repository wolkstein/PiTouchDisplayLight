---
id: T-0074
title: A way back from the editor's layout to the layout of the app configuration
type: feature
state: draft
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: []
commits: []
---

## Goal

As soon as a layout was saved in the editor, the app uses it and ignores the layout options of
the app configuration (`DOCS.md`, "Editor"). Nothing says how to go back, and there is no way a
user can take: the editor's layout is the file `/data/panel.json` in the app's own data folder,
which Home Assistant does not show. Remark of an outside reader, given to the planner by the
maintainer on 30 December 2026.

## Context

- `config.c` reads `/data/panel.json` when it exists (`ptdl_config_panel_json`, near line 173
  and 230); `web.c` serves and stores it through `api/config`. No code removes the file.
- Uninstalling the app removes its data; that is the only way back today.

## Scope

To be worked out when this is planned. Possible: a button in the editor, "Use the layout of the
app configuration again", that asks once and then removes the stored layout and rebuilds the
panel; a line in `DOCS.md`. To be decided: whether the editor then shows the configuration's
layout as its starting point, as on first use.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Functional test

_To be written with the plan._

## Log

- 2026-12-30 planner-fable: drafted.

## Result
