---
id: T-0112
title: README: pictures of the flush mount and the STEP files of frame and bezel
type: docs
state: done
tier: small
review: planner
created: 2027-01-02
updated: 2027-01-02
depends: []
context: [README.md, docs/PROJECT.md]
commits: [c280644, 578ecbe, 385b952, 3f104bb, f5e3ba2]
---

## Goal

The README shows how the panel is meant to be built in: the maintainer's mount for a cutout in a
furniture panel, in pictures, with the two parts as STEP files to take. A reader who searches for
a display for a camper van sees at once what a panel without a kiosk and without extra hardware
looks like when it is installed.

## Context

- The maintainer added the part "Best Use Case: Campervans, RVs, Boats & Off-Grid Setups" to the
  README himself (commit 568ed02, 2 January 2027, pushed). It went in without a ticket; this
  ticket is the one that takes it over, as the workflow asks for a small change from outside the
  ticket routine. Its text is the maintainer's and is not changed here.
- He put four pictures into `docs/images/` (drawn from his CAD model: the mount exploded and
  assembled, each from the front and from the back) and two STEP files into `docs/stepfiles/`:
  the frame and the bezel. The planner looked at all four pictures and at the headers of the STEP
  files: no name, no address and no path of a private machine is in them (author and organisation
  are empty, the products are named "Rahmen" and "Blende").
- What the pictures show: the frame sits in a cutout of the panel and is screwed to it; the
  display is screwed into the frame, with the Raspberry Pi on its back; the bezel covers the frame
  and the edge of the cutout.
- Everything in the repository is English, so the files get English names, in the manner of the
  pictures that are there (`weather.png`, `power-bank.png`).
- Not known to the planner and so not claimed in the text: how the parts are made (printed or
  milled), for which thickness of panel, the size of the cutout, the screws.

## Scope

- Rename the six files (they are not in git yet):
  `docs/images/mount-exploded-front.png`, `mount-exploded-back.png`, `mount-assembled-front.png`,
  `mount-assembled-back.png`; `docs/stepfiles/van-display-frame.step`, `van-display-bezel.step`.
- `README.md`: a part "Built into a panel" directly after "Best Use Case": the four pictures as the
  other pictures of the README are set (linked, with a width and an alt text), two or three
  sentences on what they show, and links to the two STEP files.
- Nothing else in the README changes. No version, no changelog: the app does not change.

## Acceptance criteria

- [x] The README shows the four pictures and links the two STEP files, and every link leads to a file
- [x] The file names are English; no German file name is left in `docs/`
- [x] `python3 tools/tickets.py check` passes

## Verification

Every `docs/...` path of the README checked against the files by a script; `tickets.py check`.
`tools/check.py` is not run: nothing of the app or the tools changes. Not verified: how GitHub
sets the pictures on the page; the maintainer looks at it after the push.

## Log

- 2027-01-02 planner-fable: written and built by the planner at the maintainer's request for a
  short ticket; the maintainer reads the text.
- 2027-01-02 planner-fable: draft -> ready
- 2027-01-02 planner-fable: ready -> in_progress
- 2027-01-02 planner-fable: in_progress -> review

- 2027-01-02 planner-fable: on the maintainer's wish the part names inside the STEP files are English
  too: "Frame" and "Bezel" in place of "Rahmen" and "Blende" (line 17 of each file, the `PRODUCT`
  entry; nothing of the geometry is touched). Not verified: opening the files in a CAD program.

- 2027-01-02 planner-fable: the maintainer added a drilling and sawing template as a PDF, first in
  German, then in English; the German one was deleted on his word before anything was committed.
  The planner read the English one: one A4 page, no metadata, no private name. It lies beside the
  STEP files as `van-display-drilling-and-sawing-template.pdf`; the README links it and gives its
  measures (cutout, screws, flange, bezel) in a small table. Not verified: a print measured against
  the two check lengths.

- 2027-01-02 planner-fable: the maintainer says he made all the files himself from his own FreeCAD
  drawings, so they come under the project's licence; the README says so under "Licence".
- 2027-01-02 wolkstein: review -> done

## Review

By the maintainer on 2027-01-02, since the planner built it: he followed the part as it grew (file
names, the part names inside the STEP files, the template, the licence) and accepted it. He says
that the frame and the bezel are his own FreeCAD drawings, and that the Raspberry Pi and the display
in the pictures are the models Raspberry Pi publishes, loaded into his drawing; the README says both.

## Result

The README has a part "Built into a panel" with four pictures, the two STEP files, a drilling and
sawing template and the measures of the cutout. Not verified: the page as GitHub sets it, a print of
the template measured against its check lengths, the STEP files opened after their part names were
changed.
