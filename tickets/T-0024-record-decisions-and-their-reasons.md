---
id: T-0024
title: Record decisions and their reasons
type: docs
state: review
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

- [x] Every decision named in the context has an entry with its reason
- [x] The file is linked from PROJECT.md and architecture.md
- [x] workflow.md says how a recorded decision is changed

## Verification

Read against the tickets T-0001 to T-0014 on 28 December 2026: no contradiction found. One
statement was corrected while writing (libcurl is initialised on the first request, not loaded
then). The links from PROJECT.md and architecture.md and the rule in workflow.md are in place.

Not verified: nobody but the author has read it. The reasons come from the planner's memory of
the conversations of 27 and 28 December; the maintainer is the one who can say whether they
are right.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 planner-fable: ready -> in_progress. Written by the planner, who holds the reasons; needs the maintainer's review
- 2026-12-28 planner-fable: in_progress -> review. Written; waits for the maintainer to read the reasons

## Result

