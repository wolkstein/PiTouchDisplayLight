---
id: T-0073
title: The app shows an icon, a logo and an introduction in the Home Assistant app store
type: feature
state: draft
tier: small
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [README.md, pi_touch_display_light/DOCS.md, pi_touch_display_light/config.yaml, pi_touch_display_light/CHANGELOG.md]
commits: []
---

## Goal

In the app store of Home Assistant the app appears without a picture and without an
introduction: the folder `pi_touch_display_light/` has no `icon.png`, no `logo.png` and no
`README.md`. Home Assistant shows these three on the app's page and in the list of apps
(`DOCS.md` is the tab "Documentation", which exists). Seen by the maintainer on 30 December 2026.

## Context

- The folder holds `CHANGELOG.md`, `CMakeLists.txt`, `DOCS.md`, `Dockerfile`, `config.yaml`,
  `src`, `web`. The Dockerfile copies only named files, so new files in the folder do not get
  into the image.
- What Home Assistant expects, from the planner's memory and to be checked by the builder
  against the developer documentation (developers.home-assistant.io, "App presentation") before
  the sizes are fixed: `icon.png` square, 128x128 recommended; `logo.png` about 250x100;
  both PNG; `README.md` is the introduction shown in the store.
- The planner drew a proposal for the icon with a script that needs only the Python standard
  library: a portrait panel in the app's colours (frame, a gauge, a bar, two tiles, a footer
  row), on a transparent ground. The maintainer decides on the motif before this is built; the
  script and the picture are outside the repository until then.
- A change in `pi_touch_display_light/**` builds and publishes a release when `main` is pushed,
  and the store shows the pictures with the new version: a line in `CHANGELOG.md` and the
  version in its four places.

## Scope

- `pi_touch_display_light/icon.png` and `logo.png`, from the motif the maintainer chose.
- `pi_touch_display_light/README.md`, short (about 15 lines): what the app is, for which
  hardware it is tested, the main features in one list, where the documentation is. No claim
  the root `README.md` does not make.
- Where the pictures come from (the script, or the source drawing) is kept in the repository
  if it is small, and named in `docs/development/architecture.md`.
- Changelog and version.

Not part of it: pictures of the panel in the store text (the root README has them).

## Acceptance criteria

- [ ] _To be written when the motif is decided_

## Verification

_To be written with the plan._

## Functional test

- [ ] After the update the app's page in Home Assistant shows the icon, the logo and the introduction

## Log

- 2026-12-30 planner-fable: drafted on the maintainer's observation.

## Result
