---
id: T-0077
title: Power bank widget: one output bar with the DC and the AC part in two colours
type: feature
state: in_progress
tier: standard
review: planner
created: 2026-12-31
updated: 2026-12-31
depends: []
context: [pi_touch_display_light/src/integrations/aferiy_p280/ui_aferiy_p280.c, pi_touch_display_light/src/integrations/aferiy_p280/REQUIREMENTS.md, pi_touch_display_light/src/integrations/README.md, pi_touch_display_light/DOCS.md, docs/development/building.md]
commits: []
functional_test: pending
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

- [ ] The widget has three bars; the Out bar reaches from the start of the bars to its number at the right edge of the card and shows the DC and AC parts in two colours
- [ ] The line below names both parts, each with a square in its colour; the card is as high as before
- [ ] The two parts of the bar together are exactly as long as the bar of the sum, and each is as long as its share of the watts
- [ ] Number and line below fit at 1000 W DC and 2800 W AC, in English and in German
- [ ] A value that is not available gives dashes and an empty bar; no output gives an empty bar
- [ ] `REQUIREMENTS.md`, `DOCS.md` and `CHANGELOG.md` describe the widget as it is; the version is 0.7.3 in every place
- [ ] `python3 tools/check.py` passes

## Verification

Render the widget with `--snapshot` and `--demo` as `docs/development/building.md` describes, and
look at the picture. Render it again with states of your own (`--states`) for: only DC, only AC,
the full output of both, no output, and one value not available. Say for each what the picture
shows. Name the colour chosen for the DC part.

## Functional test

- [ ] On the display the Out row shows the sum, and the DC and AC parts can be told apart by their colours at a glance
- [ ] The grey numbers of the two parts add up to the number of the row, with a DC and an AC load connected

## Log

- 2026-12-31 planner-fable: written on the maintainer's wish. Full scale of the sum and the
  colours are the planner's choice; the maintainer sees them in the rendered picture at the
  review.
- 2026-12-31 planner-fable: draft -> ready
- 2026-12-31 wolkstein: functional test none -> pending
- 2026-12-31 planner-fable: changed before building, on the maintainer's second thought: the Out
  bar takes the whole width, the two parts stand in a line below, the card keeps its height.
- 2026-12-31 wolkstein: ready -> in_progress. Branch ticket/T-0077

## Result
