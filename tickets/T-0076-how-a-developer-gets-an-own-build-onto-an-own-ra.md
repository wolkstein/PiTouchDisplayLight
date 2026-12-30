---
id: T-0076
title: How a developer gets an own build onto an own Raspberry Pi with the display
type: investigation
state: draft
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/development/building.md]
commits: []
---

## Goal

Someone who has a Raspberry Pi with the display and changes the app cannot find out how to get
the changed app onto the device. `image:` in `config.yaml` and `repository.yaml` point to the
maintainer's account; the maintainer's own way is to push `main`, which publishes a release.
Remark of an outside reader, given to the planner by the maintainer on 30 December 2026.

## Context

- `.github/workflows/image.yaml` builds the image for arm64 and pushes it to
  `ghcr.io/<owner of the repository>/pi-touch-display-light`; `config.yaml` names
  `ghcr.io/wolkstein/pi-touch-display-light` as `image:`.
- Two ways are thinkable, neither tried: a fork whose `image:` and `repository.yaml` name the
  fork's owner, installed as its own app repository; or the app folder copied into the local
  apps folder of Home Assistant OS without the `image:` line, so that the Supervisor builds it
  on the device (1 GB of RAM may not be enough for the build).

## Scope

Find out by trying which way works, with what effort, and what it costs on the device. Then a
part in `building.md`. To be planned; trying it needs the maintainer's device or a second one.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Functional test

_To be written with the plan._

## Log

- 2026-12-30 planner-fable: drafted.

## Result
