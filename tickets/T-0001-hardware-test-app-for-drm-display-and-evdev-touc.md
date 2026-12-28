---
id: T-0001
title: Hardware test app for DRM display and evdev touch
type: feature
state: done
tier: complex
created: 2026-12-27
updated: 2026-12-28
depends: []
context: []
commits: [afb837a, 4145bab]
---

## Goal

Prove that a native program can drive the Raspberry Pi Touch Display 2 directly from a Home Assistant app container, without X11 or a browser. A browser kiosk had failed on the 1 GB Raspberry Pi 5.

## Context

C with LVGL 9.6.1, Linux DRM (dumb buffers) for output and evdev for touch. The app is built as a container image by GitHub Actions on an arm64 runner and pulled by Home Assistant from GHCR. `config.yaml` passes the DRM and input devices into the container.

## Scope

The test screen, the container image, the app manifest and the build workflow. No Home Assistant connection yet.

## Acceptance criteria

- [x] The app starts on Home Assistant OS and shows a test screen on the display
- [x] Touch works: the four corners can be confirmed and a slider follows the finger
- [x] The image is built and published by GitHub Actions

## Verification

Verified on the maintainer's device (Raspberry Pi 5 with 1 GB RAM, Home Assistant OS, Touch Display 2 in portrait): colours and corners correct, slider smooth, DRM on /dev/dri/card0 without extra privileges, about 8.5 MB RSS. One unexplained silent exit of version 0.1.0 remained, see T-0015.

## Log

- 2026-12-27 planner: backfilled from the commit history and the development notes of 27 and 28 December 2026.

## Result

Version 0.1.0. The first workflow run failed on invalid YAML (a colon inside a plain scalar); fixed in the second commit. Lesson: parse every YAML file before committing.
