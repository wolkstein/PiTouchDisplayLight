---
id: T-0024
title: Record decisions and their reasons
type: docs
state: ready
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md]
commits: []
---

## Goal

Decisions of the first days and their reasons are scattered over tickets and a conversation. A later planner who does not know why something is the way it is may undo it. Collect them in one short, numbered list.

## Context

The planner of 27 and 28 December 2026 holds these reasons and writes this document itself; a builder could not, since the reasons are not in the repository yet. Decisions to record: native DRM instead of a browser; C with LVGL; own minimal WebSocket and HTTP code instead of libraries; TinyTTF with DejaVu and Material Design Icons; connection through the Supervisor proxy; layout stored in `/data/panel.json` with the app options as starting point; own editor because the options schema has no entity selector; the panel never assumes a state; no own maths where Home Assistant has helpers (energy, trip meter); display off by DPMS and no drawing while off; helper threads only for blocking jobs; no position sent to the internet except by the places widget, rounded; which Overpass servers and why not the main one; Wikipedia only by article title; advice numbers only when verified; libcurl as the one accepted dependency for HTTPS; `.claude/` not in the repository.

## Scope

`docs/development/decisions.md`: numbered entries (D-001 ...), each with the decision, the reason, and what would have to be true to revisit it. Linked from PROJECT.md and architecture.md. A rule in workflow.md: a ticket that changes a recorded decision says so and updates the entry.

## Acceptance criteria

- [ ] Every decision named in the context has an entry with its reason
- [ ] The file is linked from PROJECT.md and architecture.md
- [ ] workflow.md says how a recorded decision is changed

## Verification

Read it against the tickets T-0001 to T-0014 for contradictions.

## Log

- 2026-12-28 planner-fable: draft -> ready

## Result

