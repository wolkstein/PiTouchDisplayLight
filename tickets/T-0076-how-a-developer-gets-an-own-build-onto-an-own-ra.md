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
- 2026-12-30 maintainer: the way to describe is the fork with its own image, installed as an app
  repository of its own. Building on the device is not followed: the only device has 1 GB of
  RAM. An emulation (QEMU), which would also allow other architectures, is not worth the effort
  now.
- 2026-12-30 planner-fable: what the fork way needs, from reading the files, none of it tried:
  the workflow `image.yaml` already pushes to the registry of the repository's owner, so a fork
  builds its own image once its Actions are switched on; the fork must change `image:` in
  `config.yaml` and the address in `repository.yaml` to its own, and must keep that change out
  of a pull request; the package on GitHub must be public for Home Assistant to pull it. Before
  this is written into `building.md` someone has to do it once with a real fork (a second
  account, or a contributor), and the two apps (the original and the fork's) must be told apart
  on one device (same slug: only one of them can be installed).
- 2026-12-30 planner-fable: asked by the maintainer whether GitHub can adapt the files of a fork,
  or whether the files can hold variables. Neither: GitHub copies a fork unchanged, and
  `config.yaml` is read by Home Assistant as plain text (it knows a placeholder for the
  architecture in `image:`, none for the owner). Proposal instead, untried: the workflow that
  builds the image also writes, in a repository that is not the maintainer's, a generated
  branch (for example `device`) whose `config.yaml` and `repository.yaml` name the fork's owner
  and whose app name says that it is a development build. Home Assistant takes a repository
  address with `#branch`, so the contributor adds `https://github.com/<owner>/<fork>#device`.
  `main` of the fork stays as it is, and nothing of this can get into a pull request.
  Correction of the entry above: the slug is not in the way. Home Assistant puts a prefix made
  from the repository's address before the slug (the installed app here is named
  `<prefix>_pi_touch_display_light`), so the original and a fork's build can both be installed;
  only one of them can use the display at a time.

## Result
