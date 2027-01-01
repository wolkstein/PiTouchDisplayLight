---
id: T-0100
title: GitHub security settings: a security policy, private reports, and updates of the actions
type: docs
state: draft
tier: small
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: []
commits: []
---

## Goal

Someone who finds a security fault knows how to report it without publishing it, and the actions
the workflows use do not grow old unnoticed.

## Context

- The repository's security overview on 2027-01-01, as the maintainer read it out: no security
  policy, private vulnerability reporting disabled, Dependabot alerts disabled, secret scanning
  enabled, code scanning "needs setup" (T-0096 brings the workflow for that; the default setup
  must stay off).
- The settings themselves are the maintainer's to switch; the repository can hold `SECURITY.md`
  and `.github/dependabot.yml`.
- The app has no package manifest Dependabot reads (LVGL is fetched by tag in CMake, packages come
  from Alpine), so its alerts would cover little; its version updates for `github-actions` would
  keep `actions/checkout` and the like current. The builder of T-0096 noted, unchecked, that the
  workflows use an old major version of `actions/checkout`.
  Confirmed on 2027-01-01 by the annotations of the CodeQL run: "Node.js 20 is deprecated ...
  actions/checkout@v4", for all three languages. All seven uses in `.github/workflows/` are `@v4`.
  A second annotation of that run needs nothing: "Cannot build an overlay-base database because
  build-mode is set to manual": the C code has to be built by hand, so the full database is right.

## Scope

To be settled with the maintainer:

1. `SECURITY.md`: what counts (see the security rating in `docs/PROJECT.md`), how to report
   (private vulnerability reporting, once enabled), what to expect from a one-person project.
2. `.github/dependabot.yml` for `github-actions`, weekly or monthly, or a decision against it.
3. A line in `CONTRIBUTING.md`.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Log

- 2027-01-01 planner-fable: draft written from the maintainer's look at the security overview.
- 2027-01-01 planner-fable: the maintainer has switched private vulnerability reporting on; the other
  switches of that page are as they were.

## Result
