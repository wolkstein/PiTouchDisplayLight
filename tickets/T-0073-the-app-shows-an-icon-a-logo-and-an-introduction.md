---
id: T-0073
title: The app shows an icon, a logo and an introduction in the Home Assistant app store
type: feature
state: done
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-31
depends: []
context: [README.md, docs/PROJECT.md, docs/development/architecture.md, pi_touch_display_light/DOCS.md, pi_touch_display_light/config.yaml, pi_touch_display_light/CHANGELOG.md, pi_touch_display_light/src/ptdl.h, tools/check/budgets.json]
commits: [d538baa]
functional_test: confirmed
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

- [x] `pi_touch_display_light/icon.png` (square) and `logo.png` exist, are written by `python3 tools/draw_icon.py`, and running the script again gives the same bytes
- [x] `pi_touch_display_light/README.md` introduces the app in about 15 lines and claims nothing the root README does not
- [x] The root README names `aarch64`, what is known about the display under Home Assistant OS, where the repository is entered, a link that adds it with one click, and a fourth step (what the display shows first, the editor under "Touch Panel")
- [x] `DOCS.md` has a part "When something does not work" with "no display found" and "a picture but no touch", each with the log line to look for and the remedy; the root README links to it
- [x] The Dockerfile's image does not grow: `python3 tools/check.py` passes with the limits unchanged
- [x] Version 0.7.2 in its four places and a line in `CHANGELOG.md`; `docs/development/architecture.md` names `tools/draw_icon.py`
- [x] Sizes and file names of the pictures and the form of the one-click link are checked against the documentation of Home Assistant, or the ticket says plainly that they could not be checked

## Verification

`python3 tools/check.py`; `python3 tools/draw_icon.py` twice with a comparison of the files; look
at both pictures (the Read tool shows a PNG) on a light and on a dark ground and say what you saw.
For "no display found": take the app's real log line from `src/` (do not invent one). After the
work: what was run, and what was not verified. Not verifiable here: how the store of Home
Assistant shows the three files.

Done on 30 December 2026 (builder):

- `python3 tools/check.py`: all steps PASS, limits unchanged (executable 895 of 1010 KiB, image
  19188 of 22000 KiB, peak memory 13696 of 16000 KiB, touch 66 of 66).
- `python3 tools/draw_icon.py` run twice: `cmp` finds both pictures identical. `icon.png` (256x256,
  4012 bytes) is byte-identical to the proposal the maintainer chose, also with the simplified arc.
  `logo.png` is 500x200, 9852 bytes; `tools/draw_icon_name.png` is 3293 bytes, made with the command
  in the script.
- Both pictures composed on white and on a near-black ground and looked at, at full and reduced size:
  the icon stands out on both; the logo's plate is distinct on white and nearly merges with the dark
  ground, motif and name stay readable on both. At 48 px the icon shows only its shape and colours.
- The default layout rendered with `--snapshot --demo`, to describe the first screen in step 4.
- Log lines in `DOCS.md`: compared with `src/main.c`; the kernel line and `ha host logs` are from T-0069.
  This part holds what T-0069 asked of `DOCS.md`.
- Home Assistant's documentation: `icon.png` PNG, square, 128x128 recommended (256x256 is kept, the
  picture the maintainer chose); `logo.png` PNG, about 250x100 recommended, other sizes fine (500x200
  is twice that); `README.md` is shown before installation
  (contributors.home-assistant.io/apps/guides/presentation). Menu "Repositories" and "Add":
  home-assistant.io/common-tasks/os/apps. The link: `redirect.json` of my.home-assistant.io
  (`supervisor_add_addon_repository`, parameter `repository_url`); the badge address answers 200.
- `.gitignore` ignores `*.png`: three exceptions were added, or the pictures would not be committed.

Not verified: how the store of Home Assistant shows the three files; that the link opens the dialog;
that step 4's "Open web UI" and sidebar entry look as written; `ha host logs` was not run here.

## Functional test

- [x] After the update to 0.7.2 the app's page in Home Assistant shows the icon, the logo and the introduction
- [x] The one-click link in the README opens the dialog of Home Assistant that adds the repository
- [x] The logo is readable in the light and in the dark theme of Home Assistant
- [x] Installation steps 1 and 4 in the README match what Home Assistant shows (menu "Repositories", "Open web UI", sidebar)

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
- 2026-12-30 ticket-builder: functional test pending -> pending
- 2026-12-30 ticket-builder: in_progress -> review. icon, logo, store introduction, installation text and fault part; 0.7.2
- 2026-12-30 wolkstein: finished ticket/T-0073 at 48f7078e32e3251a8d041e0e2b133d9d8dd204ac
- 2026-12-30 planner-fable: review, accept. Read every changed text against the source: the two
  log lines exist in `main.c`, the default layout is the one weather widget step 4 names, the
  kernel line is the one of T-0069. Looked at both pictures. `python3 tools/check.py` on the
  squashed change: all steps pass, touch 66 of 66, image 19188 of 22000 KiB; drawing the
  pictures again changes no file. The exceptions in `.gitignore` were needed and are right.
  Honest limits of the text, kept from the builder's report: the advice for a dark display is
  reasoning, not an observed case; the sidebar entry is worded with "if the app is shown there".
- 2026-12-30 planner-fable: review -> done
- 2026-12-30 maintainer: functional test, ticked item(s) 1. Seen by the maintainer in the store and on the app's page right after the push, before the update was installed: icon, logo with the name, and the new introduction.
- 2026-12-30 maintainer: functional test, ticked item(s) 2. The link opens the dialog. It went to another of the maintainer's Home Assistant instances: the address is the one stored in the browser for my.home-assistant.io, not a matter of this repository.
- 2026-12-31 maintainer: functional test, ticked item(s) 3. The maintainer saw the logo in Home Assistant in the light theme and now also in the dark one; readable in both.
- 2026-12-31 maintainer: functional test, ticked item(s) 4. Installation steps 1 and 4 of the README match what Home Assistant shows.
- 2026-12-31 maintainer: functional test pending -> confirmed

## Result

The app folder has `icon.png` (256x256, a portrait panel in the app's colours), `logo.png` (500x200, the motif and the name on a dark plate) and a `README.md` of 14 lines as the introduction in the store; `tools/draw_icon.py` writes both pictures with the standard library, the name comes from `tools/draw_icon_name.png`. The root README's installation part names `aarch64`, what was seen of the display on one device, a one-click link and the menu for adding the repository, and a fourth step. `DOCS.md` has the part "When something does not work" (no display found; a picture but no touch), which also closes T-0069. Version 0.7.2. Sizes, file names and the link were checked against the documentation of Home Assistant; how the store shows them is the functional test.
