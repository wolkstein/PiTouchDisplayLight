---
id: T-0073
title: The app shows an icon, a logo and an introduction in the Home Assistant app store
type: feature
state: in_progress
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [README.md, docs/PROJECT.md, docs/development/architecture.md, pi_touch_display_light/DOCS.md, pi_touch_display_light/config.yaml, pi_touch_display_light/CHANGELOG.md, pi_touch_display_light/src/ptdl.h, tools/check/budgets.json]
commits: []
functional_test: pending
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

Added on 30 December 2026, from the remarks of someone who read the repository from outside
(given to the planner by the maintainer; each checked against the repository and found true):

- Root `README.md`, "Installation": it does not say that the app is built for `aarch64` only
  (`config.yaml`, `arch`), nor whether the display has to be set up in Home Assistant OS first
  (open question to the maintainer, see the log). Step 1 does not say where the repository is
  entered (the menu "Repositories" of the app store); a button through my.home-assistant.io
  that adds the repository with one click is missing (the builder checks the exact form of that
  link in the documentation of my.home-assistant.io). The steps end at the log: a fourth step
  is missing, what the display shows first and that the layout is changed under "Touch Panel"
  in the sidebar.
- No part on faults. Two are known: no display found, and a picture without touch. For the
  second, T-0069 holds the evidence: the kernel log line `Goodix-TS ...: probe with driver
  Goodix-TS failed`, the app's line `WARNING: no touch device found, display runs without
  input`, and that a restart of the whole system (not of the app) brings the touch back. A
  short part "When something does not work" in `DOCS.md` with these two, each with the log line
  to look for and the remedy; the root README links to it. This closes T-0069.

Not part of it: a way back from the editor's layout to the configuration (T-0074, it needs a
change to the app). Not part of it: pictures of the panel in the store text (the root README has them).

## Decided by the maintainer on 30 December 2026

- The icon is the planner's proposal: a portrait panel in the app's colours on a transparent
  ground. The script that draws it (Python standard library only) and the picture lie outside
  the repository in `/tmp/claude-1000/s/536907438815/scratchpad/icon/` (`draw.py`, `icon.png`,
  256x256). Take the script into the repository as `tools/draw_icon.py`, tidy it (it holds an
  odd loop for the round ends of the arc that may be simplified as long as the picture stays the
  same to the eye), and let it write both pictures into the app folder.
- The logo is the same motif with the name "Pi Touch Display Light" beside it, 500x200. The
  store shows it on a light or on a dark page, so the logo gets a dark plate with round corners
  in the panel's background colour `0x0f1318` behind motif and name, and the name in `0xe6e9ee`.
  The standard library cannot set type: render the name once with a free typeface (Montserrat
  if a package has it, else DejaVu Sans, bold) in a throw-away Docker container, and keep the
  result so that `tools/draw_icon.py` needs no Docker afterwards (for example the name as a
  small PNG or as rows of coverage values beside the script, under `tools/`). Say in the script
  how the name was made. If this turns out to need more than a small file, stop and report.
- The display: the maintainer's Raspberry Pi Touch Display 2 ran under Home Assistant OS at once,
  with nothing to set up; the boot messages and later the console of Home Assistant appear on
  it before the app is started. It is connected to the display connector of the Raspberry Pi 5
  that is nearer to the micro-HDMI sockets; the other connector is untried. Write it as that:
  what was seen on one device.

## Acceptance criteria

- [ ] `pi_touch_display_light/icon.png` (square) and `logo.png` exist, are written by `python3 tools/draw_icon.py`, and running the script again gives the same bytes
- [ ] `pi_touch_display_light/README.md` introduces the app in about 15 lines and claims nothing the root README does not
- [ ] The root README names `aarch64`, what is known about the display under Home Assistant OS, where the repository is entered, a link that adds it with one click, and a fourth step (what the display shows first, the editor under "Touch Panel")
- [ ] `DOCS.md` has a part "When something does not work" with "no display found" and "a picture but no touch", each with the log line to look for and the remedy; the root README links to it
- [ ] The Dockerfile's image does not grow: `python3 tools/check.py` passes with the limits unchanged
- [ ] Version 0.7.2 in its four places and a line in `CHANGELOG.md`; `docs/development/architecture.md` names `tools/draw_icon.py`
- [ ] Sizes and file names of the pictures and the form of the one-click link are checked against the documentation of Home Assistant, or the ticket says plainly that they could not be checked

## Verification

`python3 tools/check.py`; `python3 tools/draw_icon.py` twice with a comparison of the files; look
at both pictures (the Read tool shows a PNG) on a light and on a dark ground and say what you saw.
For "no display found": take the app's real log line from `src/` (do not invent one). After the
work: what was run, and what was not verified. Not verifiable here: how the store of Home
Assistant shows the three files.

## Functional test

- [ ] After the update to 0.7.2 the app's page in Home Assistant shows the icon, the logo and the introduction
- [ ] The one-click link in the README opens the dialog of Home Assistant that adds the repository
- [ ] The logo is readable in the light and in the dark theme of Home Assistant

## Log

- 2026-12-30 planner-fable: drafted on the maintainer's observation.
- 2026-12-30 planner-fable: scope widened by the remarks on the installation text; tier raised
  to standard. Open questions to the maintainer before this is ready: the motif of the icon;
  whether the logo carries the name; whether the Touch Display 2 runs under Home Assistant OS
  without any setup, or what had to be set.
- 2026-12-30 planner-fable: the maintainer answered the three questions; see "Decided by the
  maintainer". Ready.
- 2026-12-30 planner-fable: functional test none -> pending
- 2026-12-30 planner-fable: draft -> ready
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0073

## Result
