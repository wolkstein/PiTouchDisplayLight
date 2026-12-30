---
id: T-0079
title: Power bank widget: the output bar is as long as the input bars
type: feature
state: in_progress
tier: small
review: planner
created: 2026-12-31
updated: 2026-12-31
depends: []
context: [pi_touch_display_light/src/integrations/aferiy_p280/ui_aferiy_p280.c, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, docs/development/building.md]
commits: []
functional_test: pending
---

## Goal

Since 0.7.3 (T-0077) the Out bar of the power bank widget reaches to the right edge of the card.
The maintainer tried it on the display on 31 December 2026: the long bar beside the two shorter
input bars spoils the look. The Out bar becomes exactly as long as the input bars, and its
number stands in the column of the other numbers. The line below with the two squares and the
two values stays as it is; the maintainer likes it.

## Context

- In `ui_aferiy_p280.c` the length of a full Out bar is `out_track`, set in `p280_build`
  (`u->out_track = inner - BAR_X - VALUE_W - 6`) and used in two places as
  `int full = r == OUT ? u->out_track : u->track;`, once in `p280_build` and once in
  `p280_update`. The number of each row is placed at `BAR_X + full + 6`.
- The full scale of the Out bar stays 3800 W, the colours and the arithmetic stay.

## Scope

1. `ui_aferiy_p280.c`: remove `out_track`; every row uses `u->track`. Correct the comment on the
   field `track`. Nothing else changes in the code.
2. `DOCS.md`, part "AFERIY P280 power bank": the sentence that begins "The Out bar uses the whole
   width of the card" no longer says so; the bar is as long as the others. Look into
   `REQUIREMENTS.md` beside the widget for the same statement and correct it if it is there.
3. Version 0.7.4 in `config.yaml`, `ptdl.h` and `docs/PROJECT.md`, and a section 0.7.4 in
   `CHANGELOG.md`: the Out bar of the power bank widget is as long as the input bars. The entry
   of 0.7.3 stays as it is.
4. Draw the README picture again as `docs/development/building.md` says for a change to this
   card (`python3 tools/check.py pictures`), and update the line count of the widget in
   `docs/development/architecture.md` if it changed.

## Acceptance criteria

- [ ] In the rendered picture the three bars begin and end at the same places, and the three numbers stand in one column
- [ ] The line below the Out bar is unchanged
- [ ] `out_track` no longer exists in the code
- [ ] `DOCS.md` and `CHANGELOG.md` describe the widget as it is; the version is 0.7.4 in every place
- [ ] `python3 tools/check.py` passes

## Verification

Render the demo picture of the widget in English and in German and say what it shows. Save both as
PNG files outside the repository and name their full paths in the report.

## Functional test

- [ ] On the display the Out bar is as long as the two input bars and the three numbers stand one below the other

## Log

- 2026-12-31 planner-fable: written after the maintainer's try of 0.7.3 on the display.
- 2026-12-31 planner-fable: draft -> ready
- 2026-12-31 wolkstein: functional test none -> pending
- 2026-12-31 wolkstein: ready -> in_progress. Branch ticket/T-0079

## Result
