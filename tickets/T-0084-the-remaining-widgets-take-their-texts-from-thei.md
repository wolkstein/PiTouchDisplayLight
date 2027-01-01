---
id: T-0084
title: The remaining widgets take their texts from their dictionaries
type: feature
state: done
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0083]
context: [docs/development/architecture.md, docs/development/decisions.md, docs/development/building.md, pi_touch_display_light/src/ptdl.h, pi_touch_display_light/src/ui_common.h, pi_touch_display_light/src/ui_weather.c, pi_touch_display_light/src/ui_energy.c, pi_touch_display_light/src/ui_switch.c, pi_touch_display_light/src/ui_places.c, pi_touch_display_light/src/places.c, pi_touch_display_light/src/places_fetch.c, pi_touch_display_light/src/places_fetch.h, pi_touch_display_light/src/integrations/aferiy_p280/ui_aferiy_p280.c]
commits: [19eda16]
functional_test: pending
---

## Goal

T-0083 made the dictionaries: one header of texts per widget, `ptdl_tr` to read a text in the
current language, and `ui_trip` as the model. This ticket converts everything else, so that no
case distinction between the two languages is left in the code.

## Context

- Read decision D-028 in `docs/development/decisions.md` and the rule on texts in
  `docs/development/architecture.md` first, and `ui_trip.c` with `ui_trip_text.h` as the model.
- What is left, counted on 1 January 2027 (lines that name `german` or `de ?`): `ui_places.c` 27,
  `places.c` 13, `ui_aferiy_p280.c` 10, `ui_energy.c` 5, `ui_weather.c` 3, `ui_switch.c` 1.
- Since T-0101 the texts named here for `places.c` are mostly in `places_fetch.c` (the table
  `kinds`, `ptdl_place_kind`, `fill_info`, the choice of the name by language); count again with
  the `grep` of the acceptance criteria, the numbers above are from before 0.7.7. Both files use
  the one dictionary `places_text.h`.
- `places.c` is not a widget: it makes texts for the places widget (the kinds of places in
  `ptdl_place_kind`, what a place offers, such as "water" or "fee") and chooses the name of a
  place by language (`name:de`, `name:en` of OpenStreetMap). Its texts go into a dictionary of
  its own, `places_text.h`. The tag suffix comes from the language's code in the table of
  `config.c`, not from a case distinction. `ptdl_place_kind(int kind, bool german)` loses its
  second argument.
- As T-0083 left it: the files of this ticket test `ptdl_info.lang == PTDL_LANG_DE`; the common
  helper for the decimal comma is `localize_decimal()` in `ui.c`; words that are the same in all
  languages today but are words (units such as "min") are rows too, so that a `printf` format with
  numbers stays a literal the compiler checks; the fuzz target `tools/check/fuzz/places.c` sets the
  language and calls `ptdl_place_kind`, so it changes with it.
- `ui_places.c` has its own copy of the decimal-comma loop; it uses the common helper.
- The weather widget's condition table holds a text per condition in both languages; it becomes
  rows of the dictionary.

## Scope

1. A dictionary and the conversion for: `ui_weather`, `ui_energy`, `ui_switch`, `ui_places`,
   `places.c` with `places_fetch.c`, and `integrations/aferiy_p280` (its header in its own folder).
2. Remove what T-0083 left in these files only to keep them building.
3. `docs/development/architecture.md`: the new files and line counts.
4. No new version: this goes out with 0.7.9 of T-0083 if that is not pushed yet; otherwise 0.7.10
   with a changelog line like that of 0.7.9. Say in the report which it was.

## Acceptance criteria

- [x] `grep -rn "german\|\bde ?" pi_touch_display_light/src` finds nothing
- [x] No text in two languages stands outside a `*_text.h` header
- [x] All rendered pictures are identical to those before the change, pixel for pixel
- [x] `python3 tools/check.py` passes

- [x] `python3 tools/check.py fuzz 60 places` passes (the fuzz target includes the places files)

## Verification

As in T-0083: pictures before and after, compared file by file. The places widget and the power
bank widget are in the pictures in both languages; say which texts no picture shows, so that the
maintainer can look at them on the device.

Done on 1 January 2027 by the builder:

- `python3 tools/check.py` (exit 0, all steps PASS), `python3 tools/check.py sanitize` (exit 0),
  `python3 tools/check.py fuzz 60 places` (exit 0, 701813 inputs).
- `python3 tools/check.py render` before and after: 17 pictures, `diff -r` finds no difference.
- Further pictures from images of both states, compared file by file, German and English: 122 states
  (mock Home Assistant: weather conditions, no weather data, energy with and without sources,
  switches, power bank; a fake map server on 127.0.0.1 with the neutral test position: all 57 kinds,
  what a place offers, directions, states of the list) and 20 with the demo data (categories and
  details). All identical; one pair first differed in the hours of the mock's forecast only, which
  follow the real clock, and was identical when drawn again.
- The English/German pairs of the code before were compared with the rows of the dictionaries by
  script: none is lost.
- In no picture: "Position changed, tap to search", "Loading Wikipedia ...", "No Wikipedia text
  available.", the prefix "Phone: ".
- Not verified: anything on the device.

Not met: `grep -rn "german\|de ?" pi_touch_display_light/src` still prints four lines of `ui_trip.c`.
They are `wide ?` (a variable named `wide`), not a test of the language; no other line matches, and
the same command with `-w` finds nothing.

## Functional test

- [ ] On the display, in German: the places widget (categories, radius, details of a place), the weather, the energy widget and the power bank widget show the same texts as before
- [ ] On the display, in German: in the details of a place the line of the phone number begins "Telefon: "; for a place with an article the panel says "Lade Wikipedia ..." while it loads, and "Kein Wikipedia-Text verfügbar." if there is none; after driving on, an empty list says "Standort geändert, zum Suchen tippen"

## Log

- 2027-01-01 planner-fable: written with T-0083.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0084
- 2027-01-01 ticket-builder: addition by the planner, on the maintainer's wish: every dictionary header
  says which column is which language, in one comment line above the table, and "To add a language" in
  architecture.md says to extend it. Done, in `ui_text.h` and `ui_trip_text.h` too.
- 2027-01-01 ticket-builder: in_progress -> blocked. BLOCKED: Work complete and verified, but the first acceptance criterion cannot be met as written: its grep matches 'wide ?' in ui_trip.c (lines 58, 182, 198, 199), which is no test of the language and a file outside this ticket. Tried: nothing else matches. Need: the planner accepts this (reword the criterion, e.g. grep -rnw german and grep -rnw 'de ?') or asks to rename the variable, then set review.
- 2027-01-01 ticket-builder: functional test pending -> pending. Still BLOCKED: Work complete and verified, but the first acceptance criterion cannot be met as written: its grep matches 'wide ?' in ui_trip.c (lines 58, 182, 198, 199), which is no test of the language and a file outside this ticket. Tried: nothing else matches. Need: the planner accepts this (reword the criterion, e.g. grep -rnw german and grep -rnw 'de ?') or asks to rename the variable, then set review.

- 2027-01-01 planner-fable: the criterion was the planner's mistake: `de ?` also matches `wide ?` of
  `ui_trip.c`. Reworded with a word boundary; the search then finds nothing (run by the planner).
- 2027-01-01 planner-fable: blocked -> in_progress
- 2027-01-01 planner-fable: in_progress -> review
- 2027-01-01 wolkstein: finished ticket/T-0084 at 1bde2d4861019cb4efb0134d1041e6e02fa7a328
- 2027-01-01 planner-fable: review -> done

## Review

By the planner, who did not build it: accept.

- The builder set the ticket to blocked because the search of the first criterion also matched
  `wide ?` in `ui_trip.c`: the planner's mistake in the criterion, reworded. The builder was right
  not to rename a variable of another ticket's file.
- Read: the changes to `places_fetch.c`, `config.c`, `ptdl.h`, `ui_energy.c`, `ui_switch.c`, the
  fuzz target, and the heads of the two places dictionaries. The kinds of places keep their numbers
  (one enum for the tags and the texts, 57 rows); the request, the rounding and the conditions of
  `places_fetch.c` are untouched; the name tag is built from the language's code.
- Run by the planner in the working tree: `python3 tools/check.py` exit 0, all nine steps PASS
  (17 pictures, touch 71 of 71, executable 906 of 1010 KiB).
- The builder's: pictures before and after identical (17 of the check, 122 states in both languages
  with a mock and a local map server, 20 with demo data), the comparison of the string literals,
  the sanitizer run, `check.py fuzz 60 places`.
- Accepted as it is: the map thread reads the language once per text where it read it once per
  answer; a change of the language during a parse could mix two languages in one list until the
  next search. The language changes only when a layout is saved.
- Not verified: the device; four texts no picture shows are in the functional test.
- Noted by the builder, not followed: `PTDL_DEMO_DETAIL=1` does not open the details when the list
  comes from a server and not from demo data; the same before this ticket.

## Result

No case distinction between the languages is left in the code: eight headers of texts, one per
widget and one for the common part. Goes out with T-0083 as 0.7.9.
