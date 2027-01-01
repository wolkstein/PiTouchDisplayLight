---
id: T-0083
title: Texts of the widgets come from a dictionary per widget: the mechanism and a first widget
type: feature
state: done
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0099]
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/decisions.md, docs/development/building.md, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/src/ui_common.h, pi_touch_display_light/src/ui.c, pi_touch_display_light/src/ui_trip.c, pi_touch_display_light/src/config.c, pi_touch_display_light/src/integrations/README.md, docs/development/reviewer.md, CONTRIBUTING.md]
commits: [1769bc5]
functional_test: pending
---

## Goal

The app knows two languages, and it knows them in about 75 places of the code as a case
distinction: `ptdl_info.german ? "Bereit" : "Ready"`, or `bool de = ptdl_info.german;` and then
`de ? ... : ...`. The maintainer, 1 January 2027: that is too explicit. The texts a widget shows
that do not come from the layout move into a dictionary, one per widget, so that a third language
is a column in the dictionaries and no change to the code of a widget, and so that whoever writes
a widget brings its languages without having to supply them for all the others. Nothing complex:
a header with a table.

This ticket builds the mechanism and converts the common part (`ui.c`) and one widget (`trip`)
as the model. T-0084 converts the rest.

## Context

- Today: `ptdl_info.german` (a `bool` in `ptdl.h`), set in `config.c` (`apply_panel` and the place
  that reads the app options) from the layout's `language`, which is `en` or `de`
  (`config.yaml`: `language: list(en|de)`). The editor has its own dictionaries (`T.en`, `T.de`
  in `web/editor.html`) and is not touched here.
- Besides texts, the language decides two things in the common part: the decimal comma
  (`fmt_number` in `ui.c`, and the same loop copied in `ui_trip.c` and `ui_places.c`), and the
  form of the date (`fmt_date`: "Thursday, 31 December" and "Donnerstag, 31. Dezember"), with
  the names of weekdays and months.
- Decided by the planner, to be recorded as decision D-028 in `docs/development/decisions.md`
  (next free number; check it):
  - A language is a number: `enum { PTDL_LANG_EN, PTDL_LANG_DE, PTDL_LANG_N }` in `ptdl.h`, and
    `ptdl_info.lang` takes the place of `ptdl_info.german`. One table in `config.c` holds what
    belongs to a language as such: its code (`"en"`, `"de"`) and whether it writes a decimal
    comma. An unknown code is English.
  - A text is one row: `typedef const char * const ptdl_text_t[PTDL_LANG_N];`, the languages in
    the order of the enum. `const char * ptdl_tr(const ptdl_text_t t)` gives the text in the
    current language, and the English one where the row has none (`NULL`) for it. So a
    dictionary may lack a language and the widget still works.
  - Each widget has its dictionary in a header of its own beside it, `ui_<name>_text.h`: an enum
    of the text ids and a `static const ptdl_text_t <name>_text[]` with designated indexes
    (`[TRIP_READY] = {"Ready", "Bereit"}`), included only by that widget. The common part has
    `ui_text.h` (weekdays, months, the date format). A widget never uses another widget's
    dictionary; what two of them need is in `ui_text.h` and reached through a helper of `ui.c`.
    An integration widget keeps its dictionary in its own folder.
  - A text may be a `printf` format. Then every language's row takes the same arguments in the
    same order and of the same types, and the header says so in a comment at that row. The
    compiler cannot check a format that is not a literal: keep such rows few, and where the
    languages need another order of words, use two texts instead of one format.
  - Not a matter of the dictionary: what comes from the layout (names, units), from Home
    Assistant (states, place names), and the log, which stays English.
- Why a header per widget and not one file for all: rule 1 (no framework, a table), and the
  independence the maintainer asks for. Why not `gettext` or files read at run time: a
  dependency and memory for two columns of text.
- The build treats warnings as the project has it; `-Wformat-nonliteral` must not become a
  reason to drop the warning flags. If it fires, stop and report.

## Scope

1. `ptdl.h`: the enum, `ptdl_text_t`, `ptdl_tr`, `ptdl_info.lang` in place of `german`; a function
   that says whether the current language writes a decimal comma. `config.c`: the table of
   languages, and both places that set the language.
2. `ui_text.h` and `ui.c`: weekdays, months and the date take their texts from the dictionary;
   `fmt_number` asks for the decimal comma. `weekday` and `fmt_date` keep their prototypes.
3. `ui_trip_text.h` and `ui_trip.c`: every text of the trip widget from its dictionary; its copy
   of the decimal-comma loop uses the common helper.
4. Until T-0084 the other files must build: give them what they need to compile with the least
   change (for example `bool de = ptdl_info.lang == PTDL_LANG_DE;` in place of the old line),
   and nothing more.
5. `docs/development/decisions.md`: D-028. `docs/development/architecture.md`: the files, "The
   widgets" (a rule on texts, and the step in "To add a widget"), the line counts.
   `src/integrations/README.md`: one rule on the dictionary.
   These documents are what a later planner, builder or contributor reads, so the rule must stand
   there and not only in this ticket:
   - `architecture.md`, "To add a widget": a new widget brings its `ui_<name>_text.h`, with every
     text it shows that does not come from the configuration; English is always filled in and is
     what a language without an entry shows.
   - `architecture.md`, a short part "To add a language": one entry in the enum and in the table of
     languages, the value in `config.yaml` and the editor, then texts widget by widget. A language
     may be given for one widget only; nobody has to translate all widgets at once. Further
     languages are welcome.
   - `src/integrations/README.md`: the same for an integration widget, whose dictionary lies in
     its own folder.
   - `docs/development/reviewer.md`: under "Project rules", a text in two languages outside a
     `*_text.h` header, or a widget without its dictionary, is a finding.
   - `CONTRIBUTING.md` (or the document for developers it points to): one sentence that
     translations of a widget are a welcome contribution, with the link to "To add a language".
6. Version 0.7.9 in the four places, and in `CHANGELOG.md`: the texts of the panel come from
   dictionaries, which prepares further languages; nothing on the panel changes.

Not in scope: a third language, the editor, the log, `DOCS.md`.

## Acceptance criteria

- [x] `ptdl_info.german` no longer exists; the language is `ptdl_info.lang`
- [x] `ui.c` and `ui_trip.c` contain no text in two languages and no `german` or `de ?`
- [x] A row without a German text shows the English one (tried, and said how)
- [x] All rendered pictures are identical to those before the change, pixel for pixel
- [x] D-028 is recorded; the architecture document and the README of the integrations describe the dictionaries
- [x] `python3 tools/check.py` passes

## Verification

Render all pictures before the change and after it (`python3 tools/check.py render`, see
`docs/development/building.md`) and compare them file by file; say how. Try the fallback once by
taking one German text out in a scratch copy.

Done by the builder (ticket-builder):

- `python3 tools/check.py render` before and after the change: `diff -r` of the two folders reports nothing,
  all 17 pictures are byte-identical.
- Those renders show the German trip widget in one state only. A script outside the repository
  (`compare.py`, in the builder's scratch folder) drew 18 more German pictures with an image of the
  unchanged HEAD and with the new one: trip meters stopped, running and paused, narrow and full width,
  with and without price, without data, and 12 dates that cover every month and every weekday. All
  identical; `running`, `nodata`, `nodata-paused` and `date-03` were looked at.
- Not drawn: the hold hint, "Quelle ist ein Messwert, kein Zähler" and the connection states other than
  "no token". For `ui.c` and `ui_trip.c` every string literal of the old file is in the new file or in
  its dictionary, except the five duration and price formats, which now take the unit as `%s`.
- Fallback: in a scratch copy the German text was taken out of the rows Monday, Ready and Zero (hold),
  the image built and a German panel drawn: it shows "Monday, 15. Juni", "Ready" and "Zero (hold)",
  the rest stays German.
- `python3 tools/check.py sanitize`: exit 0, sanitizer build, 17 pictures and 71 of 71 touch cases pass.
- `python3 tools/check.py fuzz 20`: exit 0, config, ha, places, web and ws pass.
- Warnings: the build step reports none with the project's flags (`-Wall -Wextra`, which do not include
  `-Wformat-nonliteral`).
- `python3 tools/check.py`, with the ticket in `review`: exit 0, every step `PASS`.
- Not verified: anything on the device.

Note: the ticket names two places in `config.c` that set the language. There is one (`apply_panel`); the
app options reach it through the layout they are copied into.

## Functional test

- [ ] With 0.7.9 the panel shows the same texts as before, in German: date, weekdays, the trip meter

## Log

- 2027-01-01 planner-fable: written on the maintainer's wish. Not started before the read of the
  whole code (T-0082) is in, because its findings may touch the same files.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 planner-fable: the faults found by T-0082 are built first (T-0085 to T-0089, version
  0.7.6); this ticket follows them and is version 0.7.7.
- 2027-01-01 planner-fable: on the maintainer's question, the rule for new widgets and for further
  languages is written into the documents that agents and contributors read (scope 5).

- 2027-01-01 planner-fable: 0.7.7 and 0.7.8 went to the places widget (T-0098 to T-0108); this ticket
  is version 0.7.9. Since it was written `places.c` was split (T-0101): `places_fetch.c` is one more
  file that must keep building (scope 4).
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0083
- 2027-01-01 ticket-builder: functional test pending -> pending
- 2027-01-01 ticket-builder: in_progress -> review. dictionaries in ui_text.h and ui_trip_text.h, ptdl_tr and the table of languages in config.c, D-028, 0.7.9; pictures unchanged
- 2027-01-01 wolkstein: finished ticket/T-0083 at fd395d76f0544987fc983b5cb0139dc65cae63df
- 2027-01-01 planner-fable: review -> done

## Review

By the planner, who did not build it: accept.

- Read: the mechanism in `ptdl.h` and `config.c`, `ui.c`, both dictionaries and the whole change to
  `ui_trip.c`. Every text that left the code is in its dictionary with the same wording; the
  indexes into `ui_text` follow `tm_wday`, `tm_mon` and `ptdl_ha_state_t`; the two format rows take
  the same arguments in both languages. The other files got only the changed test of the language.
- Run by the planner in the working tree: `python3 tools/check.py` exit 0, all nine steps PASS
  (17 pictures, touch 71 of 71).
- The builder's: the pictures before and after are the same files (17 of the check, 18 more in
  German for the trip meter and the date), the fallback to English tried in a scratch copy, the
  sanitizer run and `check.py fuzz 20` with all five targets.
- Not verified: the device (functional test).
- Noticed by the builder, older than this ticket: a wide trip meter whose source has no unit shows
  the price as "41,9 ct/". Noted in T-0091.

## Result

The mechanism is there (D-028), with `ui_text.h` for the common part and `ui_trip_text.h` as the
model. The other widgets still test the language in the code; T-0084 converts them. Version 0.7.9.
