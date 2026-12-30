---
id: T-0078
title: An outside look at the security-relevant code (token, editor server, internet)
type: investigation
state: draft
tier: standard
review: planner
created: 2026-12-31
updated: 2026-12-31
depends: []
context: []
commits: []
---

## Goal

Every change to this app was written by an AI agent and reviewed by another model of the same
family; the maintainer has read the C sources in samples, not in full (said on 31 December
2026). A fault that this family of models overlooks as a rule passes builder and reviewer alike.
The parts where such a fault would matter most get a look from outside: by a person who reads
C, or by a model of another maker. The result is published, whatever it is.

## Context

- The parts in question, about 1800 of the 4200 lines in `pi_touch_display_light/src/`:
  `ha.c` (584 lines: the Supervisor token, the connection to Home Assistant, service calls),
  `ws.c` (184: our own WebSocket client), `web.c` (145: the HTTP server of the editor behind
  ingress), `places.c` (545: the one part that asks the internet, through libcurl, with a
  rounded position), and how `config.c` (318) takes what the editor sends and writes
  `/data/panel.json`.
- What the app is allowed to do stands in `pi_touch_display_light/config.yaml`; the decisions
  behind it are D-005, D-006, D-011, D-016 to D-019 and D-021 in
  `docs/development/decisions.md`.
- Questions for the reviewer: Can anything a server, Home Assistant or the editor sends write
  outside its buffer or make the app run something? Does the token stay inside the app (log,
  files, requests to the internet)? Does the editor's server answer anyone but the ingress
  gateway? Does anything reach the internet that D-016 to D-019 do not name? Is there code that
  does something no ticket asks for?

## Scope

To be worked out with the maintainer: who looks (a person the maintainer knows, a request to
the community, a model of another maker run by the maintainer), in which form the findings come
back, and where the result stands (a document under `docs/` and a sentence in the README). Each
finding becomes a ticket. Not in scope: fixing anything here.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Functional test

_None._

## Log

- 2026-12-31 planner-fable: drafted on the maintainer's wish for disclosure. Until it is done,
  what can be said in public is: developed with AI agents under a fixed process, reviewed by AI,
  read by the maintainer in samples.

## Result
