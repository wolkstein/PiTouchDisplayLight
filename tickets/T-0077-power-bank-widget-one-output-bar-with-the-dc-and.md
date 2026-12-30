---
id: T-0077
title: Power bank widget: one output bar with the DC and the AC part in two colours
type: feature
state: ready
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
colours, the number beside it is the sum, and behind it the two parts stand as numbers in grey,
the way the AC in row says how much of it charges the battery.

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
- The card gets one row lower. The text right of the bars has `TEXT_W` 304 px: the number
  (`VALUE_W`) and the grey text. The longest grey text of the new row is longer than "1001 W
  charging"; at the full output of both it must still fit, without being cut and without
  touching the card's edge. If it does not fit, the bars may get shorter for all rows.

## Scope

1. `ui_aferiy_p280.c`: the rows are DC in, AC in, Out ("Out" / "Aus"). The Out row: the bar as
   long as the sum asks for, in two parts and two colours; the number is the sum in whole watts;
   behind it in grey both parts, for example `23 W DC · 808 W AC`. While one of the two values is
   not available, the row shows a dash and no parts, as a row does today. With no output the bar
   is empty, the number is `0 W` and the grey text is empty.
2. The demo values stay; with them the picture shows both parts.
3. `REQUIREMENTS.md` (full scales, what the widget works out) and the part "AFERIY P280 power
   bank" of `DOCS.md` (the list of bars, the sentence on the scales, the table) describe three
   bars and the new row.
4. `docs/development/architecture.md`: the line counts of the widget, if they change.
5. Version 0.7.3 in `config.yaml`, `ptdl.h`, `docs/PROJECT.md`, and a line in `CHANGELOG.md`.

Not in scope: the input rows, the entities read, the editor.

## Acceptance criteria

- [ ] The widget has three rows; the Out row shows the sum as bar and as number, and the DC and AC parts in two colours and as grey numbers
- [ ] The two parts of the bar together are exactly as long as the bar of the sum, and each is as long as its share of the watts
- [ ] The grey text fits at 1000 W DC and 2800 W AC, in English and in German
- [ ] A value that is not available gives a dash and no parts; no output gives an empty bar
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

## Result
