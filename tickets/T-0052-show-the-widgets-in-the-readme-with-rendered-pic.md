---
id: T-0052
title: Show the widgets in the README with rendered pictures
type: docs
state: done
tier: standard
created: 2026-12-29
updated: 2026-12-30
depends: []
context: [README.md, tools/check.py, docs/development/building.md, tools/check/cases.json]
commits: [f67d6d7]
functional_test: confirmed
---

## Goal

`README.md` shows what the panel looks like, with pictures the app renders itself, so that no picture holds anything of a private installation and every picture can be made again from the code. Asked for by the maintainer on 29 December 2026: the English version, in portrait.

## Context

- `python3 tools/check.py render DIR` writes the pictures of all check layouts with demo data: 720x1280, 8-bit RGB PNG, about 2.7 MB each because the app writes them almost uncompressed (filter 0). Tried by the planner: compressing the same pixel rows again with `zlib` level 9 from the standard library gives 33 to 64 KiB per picture. No picture tool (Pillow, ImageMagick) is installed, and none may be required.
- `tools/check.py` already reads PNG files (see where it uses `zlib` and `IHDR`).
- The pictures wanted: `english-tab0.png` (weather), `english-tab1.png` (controls), `english-tab2.png` (energy), `english-tab3.png` (places), `power_en-tab0.png` (the power bank widget). In the last one the widget's card ends at about row 332; below it is a second card that exists only for the check (a hint for a wrong entity) and then empty space.
- Why portrait, in the maintainer's words: the Raspberry Pi Touch Display 2 comes without rotation and is upright by default, the app draws through DRM as the display is, and there is no setting for the orientation yet.
- The image of the app is built from `pi_touch_display_light/` only, and its workflow runs only for changes there. Pictures outside that folder do not get into the image.

## Scope

1. `tools/check.py`: a new command `python3 tools/check.py pictures` that renders as `render` does (into a temporary directory) and writes five files into `docs/images/`: `weather.png`, `controls.png`, `energy.png`, `places.png` (the four English tabs, whole) and `power-bank.png` (the first 344 rows of `power_en-tab0.png`). Each is written as a valid PNG with the same pixels, compressed with `zlib` level 9, standard library only. If 344 rows cut into the card or leave more than a few rows of the second card, choose the row that ends just below the first card and say so. The full check (`python3 tools/check.py` without a command) does not run this and does not compare the files.
2. Run it and commit the five files.
3. `README.md`: a section `## What it looks like` after "Features", with the four tab pictures side by side (HTML `<img>` with `width="180"` and an `alt` text each, linked to the file) and the power bank picture below them (`width="360"`), and two or three sentences: the pictures are drawn by the app itself with demo data (`--snapshot --demo`); they are upright, 720x1280, because that is how the Raspberry Pi Touch Display 2 is built and the app draws to the display as it is; a setting for the orientation does not exist yet.
4. `docs/development/building.md`: where the commands of `tools/check.py` are described, one or two lines on `pictures`: what it writes and when to run it (after a change that alters one of these views, in the same commit).

No changelog line and no version bump: the app does not change. Nothing in `pi_touch_display_light/` changes.

## Acceptance criteria

- [x] `python3 tools/check.py pictures` writes the five files, each a valid PNG of the right size (720x1280, the power bank one 720 wide and cut below its card), together below 400 KiB
- [x] Running it twice gives byte-identical files
- [x] `README.md` shows the pictures in the new section with the sentences on demo data and orientation
- [x] `python3 tools/check.py` passes; nothing in `pi_touch_display_light/` is changed

## Verification

- `python3 tools/check.py pictures`: `PASS  pictures (5 pictures in docs/images, 250 KiB)`. Sizes in bytes: `weather.png` 65634, `controls.png` 59366, `energy.png` 48342, `places.png` 57097 (each 720x1280), `power-bank.png` 25625 (720x344).
- A second run (`--quick pictures`) gave byte-identical files (`sha256sum -c`). A script compared the pixel rows of each file with a fresh render and checked signature and chunk checksums: all five equal.
- Looked at all five: weather tab (current weather, hourly and daily forecast, footer buttons); controls tab (small weather, gauge, bar, value, two switches, trip meter); energy tab (table and bars per day); places tab (category buttons, four demo places); power bank (82 % + 64 %, +978 W, four power bars). The crop at 344 rows ends about 12 rows below the card and shows nothing of the second card, so the row of the ticket stayed.
- `python3 tools/check.py`: all seven steps PASS. Nothing in `pi_touch_display_light/` changed.
- `.gitignore` ignores `*.png` except `docs/*.png`, which does not cover `docs/images/`. The five files were added with `git add -f`; `.gitignore` is not in the scope and is unchanged. They are tracked, so later changes to them show up; a further picture in that folder would be ignored until a line `!docs/images/*.png` is added.
- Not verified: how GitHub shows the section (see Functional test).

## Functional test

- [x] The maintainer looks at the README on GitHub: the pictures appear, side by side, and are readable

## Log

- 2026-12-29 planner-fable: functional test none -> pending. How GitHub shows the README can only be seen there
- 2026-12-29 wolkstein: draft -> ready. Written out by the planner
- 2026-12-29 wolkstein: ready -> in_progress. Branch ticket/T-0052
- 2026-12-29 ticket-builder: in_progress -> review. pictures command, five pictures, README section, note in building.md; pictures added with git add -f (.gitignore)
- 2026-12-29 wolkstein: finished ticket/T-0052 at 27591d99365cfef8bc9f57f802d7fdc3de60debe
- 2026-12-29 planner-fable: review -> done. Reviewed by the planner, see Result
- 2026-12-30 maintainer: functional test, ticked item(s) 1. ticked on GitHub
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

`README.md` has the section "What it looks like" with four tab pictures and the power bank widget, drawn by the app with demo data. `python3 tools/check.py pictures` writes them to `docs/images/` (250 KiB together).

Review by the planner: the diff was read; the pictures of the controls tab and of the power bank were looked at; `python3 tools/check.py --quick` passed in the working tree (the builder ran the full check). Added at the review: `.gitignore` ignored `docs/images/`, so the builder had to force the files in; the folder is now excepted, so that a later picture is not left out silently.

Not verified: how GitHub shows the section, see Functional test. Follow-up: T-0053, the English places picture shows two German words from the demo data.
