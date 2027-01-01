---
id: T-0079
title: Power bank widget: the output bar is as long as the input bars
type: feature
state: done
tier: small
review: planner
created: 2026-12-31
updated: 2027-01-01
depends: []
context: [pi_touch_display_light/src/integrations/aferiy_p280/ui_aferiy_p280.c, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, docs/development/building.md]
commits: [f731a3a]
functional_test: confirmed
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

- [x] In the rendered picture the three bars begin and end at the same places, and the three numbers stand in one column
- [x] The line below the Out bar is unchanged
- [x] `out_track` no longer exists in the code
- [x] `DOCS.md` and `CHANGELOG.md` describe the widget as it is; the version is 0.7.4 in every place
- [x] `python3 tools/check.py` passes

## Verification

Render the demo picture of the widget in English and in German and say what it shows. Save both as
PNG files outside the repository and name their full paths in the report.

- `python3 tools/check.py` passed on all nine steps (build with no warnings, render of 17 pictures,
  budgets, mock test, touch 66 of 66, YAML, editor script, rules, tickets).
- `python3 tools/check.py render <scratch>` and `pictures`: the English picture `power_en-tab0.png`
  and the German `power_de-tab0.png` were looked at. In both the DC in, AC in and Out bars end at the
  same x, all three numbers end in one column, and the line with the two squares (`DC 23 W`, `AC 808 W`)
  stands below the Out bar as before. The bars of the German picture differ from the English only in
  the labels.
- Saved as `/tmp/claude-1000/s/536907438815/scratchpad/t79/power-bank-en.png` and
  `/tmp/claude-1000/s/536907438815/scratchpad/t79/power-bank-de.png` (the card and the wrong-entity
  card of the demo layout, full picture).
- The README picture `docs/images/power-bank.png` was written again by `pictures` and is in the commit.
- The line below the bar was not compared pixel for pixel with the 0.7.3 picture; its code is not
  changed by this ticket (only the bar and number lines are).
- Not verified here: the real display, and how the numbers look with real Home Assistant values.

## Functional test

- [x] On the display the Out bar is as long as the two input bars and the three numbers stand one below the other

## Log

- 2026-12-31 planner-fable: written after the maintainer's try of 0.7.3 on the display.
- 2026-12-31 planner-fable: draft -> ready
- 2026-12-31 wolkstein: functional test none -> pending
- 2026-12-31 wolkstein: ready -> in_progress. Branch ticket/T-0079
- 2026-12-31 builder: in_progress -> review
- 2026-12-31 builder: in_progress -> review. Output bar as long as the input bars (0.7.4); check.py passes, pictures in en and de
- 2026-12-31 builder: functional test pending -> pending
- 2026-12-31 wolkstein: finished ticket/T-0079 at d0c2045ecb15eb728b16662426b8a59d6624d507
- 2026-12-31 planner-fable: review, accept. Read every changed line and looked at the German
  demo picture: the three bars begin and end at the same places, the three numbers stand in one
  column, the line below is as before. The full check passes on the squashed change.
- 2026-12-31 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 1. Tried with 0.7.4 on the display: the bar is as long as the input bars and looks right. The values agreed with the power bank's own display and with the sensors in Home Assistant; DC and AC are kept apart and assigned rightly.
- 2027-01-01 maintainer: functional test pending -> confirmed

## Result

The Out bar of the power bank widget is as long as the two input bars, and its number stands in the column of the other numbers. `out_track` is gone. Version 0.7.4.
