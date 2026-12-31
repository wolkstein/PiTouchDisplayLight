---
id: T-0077
title: Power bank widget: one output bar with the DC and the AC part in two colours
type: feature
state: done
tier: standard
review: planner
created: 2026-12-31
updated: 2026-12-31
depends: []
context: [pi_touch_display_light/src/integrations/aferiy_p280/ui_aferiy_p280.c, pi_touch_display_light/src/integrations/aferiy_p280/REQUIREMENTS.md, pi_touch_display_light/src/integrations/README.md, pi_touch_display_light/DOCS.md, docs/development/building.md]
commits: [f7c9fed]
functional_test: confirmed
---

## Goal

The power bank widget shows what goes out in two bars, DC out and AC out. Whoever wants to know
what the power bank delivers in all has to add the two numbers. Asked for by the maintainer on
31 December 2026: one bar "Out" shows the whole output, its DC part and its AC part in two
colours, and the number behind it is the sum. The bar uses the whole width of the card, because
no grey text stands beside it; the two parts stand as numbers in grey in the line below. The
card stays as high as it is, and the output is what the eye finds first.

## Context

- The widget is `ui_aferiy_p280.c`, 205 lines. It has four rows (`DC_IN`, `AC_IN`, `DC_OUT`,
  `AC_OUT`) from the table `rows[]`. The AC in row is the model for the new row: a bar
  (`bar[AC_IN]`) with a second box on top of it (`charge_bar`) whose length is the share of the
  part in the whole, and a grey label (`charge`) right of the number.
- The values do not change: the whole output is `_output_power`, the AC part is
  `_total_output_power`, the DC part is the difference; `REQUIREMENTS.md` says why the names
  mislead. A value that would be negative is shown as 0. No entity is added or dropped, so the
  widget still reads twelve.
- The length of a bar is the square root of its share of the full scale. The new bar has one full
  scale for the sum: 3800 W (AC out 2800 W and the 1000 W the DC row ended at). The two parts
  share the length of the bar in proportion to their watts, as the charging part does in AC in.
- Decided by the planner, to be confirmed by the maintainer on the display: the AC part keeps
  the orange of today's output bars (`COL_OUT`); the DC part gets a second colour that cannot be
  mistaken for the orange, the green of the inputs or the grey. Take one the app already uses if
  one fits, otherwise a blue. The DC part stands left, the AC part right of it, and the grey text
  names them in the same order.
- The card keeps its height: the Out row takes the place of the two output rows. Its bar and its
  number are in the first of them, the two parts as text in the second.
- The bars of the input rows end where they end today, because the grey text of AC in needs the
  room right of the numbers (`TEXT_W`). The Out row has no text there: its number stands at the
  right edge of the card and its bar reaches up to that number, so it is clearly longer than
  the input bars.
- The line below starts where the bars start. Each part is named with a small square in the
  colour of its part of the bar, so that nobody has to learn which colour is which: for example
  a blue square, `DC 23 W`, an orange square, `AC 808 W`. The text is grey and small (`f_s`).
  The squares are the planner's addition to the maintainer's wish.

## Scope

1. `ui_aferiy_p280.c`: the rows are DC in, AC in, Out ("Out" / "Aus"). The Out row: the bar over
   the whole width up to its number, as long as the sum asks for, in two parts and two colours;
   the number at the right edge is the sum in whole watts; in the line below both parts with
   their squares. While one of the two values is not available, the row shows a dash, an empty
   bar and dashes for the parts. With no output the bar is empty and the numbers are `0 W`.
2. The demo values stay; with them the picture shows both parts.
3. `REQUIREMENTS.md` (full scales, what the widget works out) and the part "AFERIY P280 power
   bank" of `DOCS.md` (the list of bars, the sentence on the scales, the table) describe three
   bars, the new row and the line below it.
4. `docs/development/architecture.md`: the line counts of the widget, if they change.
5. Version 0.7.3 in `config.yaml`, `ptdl.h`, `docs/PROJECT.md`, and a line in `CHANGELOG.md`.

Not in scope: the input rows, the entities read, the editor.

## Acceptance criteria

- [x] The widget has three bars; the Out bar reaches from the start of the bars to its number at the right edge of the card and shows the DC and AC parts in two colours
- [x] The line below names both parts, each with a square in its colour; the card is as high as before
- [x] The two parts of the bar together are exactly as long as the bar of the sum, and each is as long as its share of the watts
- [x] Number and line below fit at 1000 W DC and 2800 W AC, in English and in German
- [x] A value that is not available gives dashes and an empty bar; no output gives an empty bar
- [x] `REQUIREMENTS.md`, `DOCS.md` and `CHANGELOG.md` describe the widget as it is; the version is 0.7.3 in every place
- [x] `python3 tools/check.py` passes

## Verification

Render the widget with `--snapshot` and `--demo` as `docs/development/building.md` describes, and
look at the picture. Render it again with states of your own (`--states`) for: only DC, only AC,
the full output of both, no output, and one value not available. Say for each what the picture
shows. Name the colour chosen for the DC part.

Done by the builder on 31 December 2026, without the display:

- DC colour: blue `0x4a9eff` (`COL_OUT_DC`), the app's default accent. AC keeps the orange `0xf08c2e`.
- `--snapshot --demo`: bars DC in, AC in, Out; Out shows a sliver of blue, then orange, `831 W`, below it
  `DC 23 W` and `AC 808 W` with their squares. The card ends at the same height as before (compared with the
  picture rendered before the change).
- States of my own: `--states` only prints states, it does not set them. They were set in the mock Home
  Assistant (`tools/mock_ha.py`, imported by a script outside the repository) and rendered with `--snapshot`:
  only DC 240 W: all blue, `240 W`, `DC 240 W`, `AC 0 W`; only AC 808 W: all orange, `DC 0 W`, `AC 808 W`;
  full (2800 W AC, 1000 W DC), English and German: the bar fills its track, blue 121 and orange 337 pixels of
  458, `3800 W`, both texts fit; no output, English and German: empty bar, `0 W`, `DC 0 W`, `AC 0 W`; AC value
  `unavailable`, English and German: empty bar, a dash, `DC —`, `AC —`; 7 W DC beside 808 W AC and 3 W AC
  beside 237 W DC: the small part is a sliver of one or two pixels.
- Seen while looking enlarged: with only DC, the orange of the AC bar showed as a rim at the round end. The AC
  bar now has no length while the AC part is 0; rendered again, no orange pixel at the end.
- `python3 tools/check.py pictures`: `docs/images/power-bank.png` of the README written again.
- `python3 tools/check.py`: passes.
- Should AC briefly be reported above the whole output, the DC part is 0, the bar is all orange with the
  length of the whole output, and the AC text shows what arrives.
- Not verified: the display (colours, readability) and real values from the power bank.

## Functional test

- [x] On the display the Out row shows the sum, and the DC and AC parts can be told apart by their colours at a glance
- [x] The grey numbers of the two parts add up to the number of the row, with a DC and an AC load connected

## Log

- 2026-12-31 planner-fable: written on the maintainer's wish. Full scale of the sum and the
  colours are the planner's choice; the maintainer sees them in the rendered picture at the
  review.
- 2026-12-31 planner-fable: draft -> ready
- 2026-12-31 wolkstein: functional test none -> pending
- 2026-12-31 planner-fable: changed before building, on the maintainer's second thought: the Out
  bar takes the whole width, the two parts stand in a line below, the card keeps its height.
- 2026-12-31 wolkstein: ready -> in_progress. Branch ticket/T-0077
- 2026-12-31 sonnet-builder: in_progress -> review. one output bar with DC (blue) and AC (orange), parts in the line below; version 0.7.3
- 2026-12-31 wolkstein: finished ticket/T-0077 at 034f6328fe05d8cfd178fce413c65785ce2090cc
- 2026-12-31 planner-fable: review, accept. Read the change to the widget line by line and looked
  at the rendered pictures (demo; full output of both, German). The bar, the sum, the two
  colours and the line below are as the ticket asks; everything fits at 3800 W. The full check
  passes on the squashed change. The README picture was drawn again, which the ticket had not
  listed and `building.md` asks for: right. Known and accepted: when the AC value is for a
  moment larger than the whole output, the parts do not add up to the number of the row, as the
  widget shows what arrives. A part of a few watts beside a large one is only a few pixels wide.
- 2026-12-31 planner-fable: review -> done
- 2026-12-31 maintainer: functional test, ticked item(s) 1, 2. Tried with 0.7.3 on the display: colours and legend can be told apart, the two values add up to the sum. The long bar spoils the look: T-0079.
- 2026-12-31 maintainer: functional test pending -> confirmed

## Result

The power bank widget has three bars: DC in, AC in and Out. The Out bar reaches to its number at the right edge of the card, ends at 3800 W, and shows the DC part in blue (`0x4a9eff`) and the AC part in orange; the number is the sum. A line below names both parts with a square in their colour. The card is as high as before. Version 0.7.3.
