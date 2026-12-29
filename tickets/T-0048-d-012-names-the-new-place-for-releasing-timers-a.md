---
id: T-0048
title: Bring D-012 in line with T-0032 and let config.c count the widget types
type: chore
state: done
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: [docs/development/decisions.md, docs/development/architecture.md, pi_touch_display_light/src/config.c]
commits: [bdba401]
---

## Goal

Two leftovers of T-0032, to be gone before the first new widget type is added (T-0039): a decision that names the old place for releasing what a widget owns, and a fixed count of the widget types in `config.c`.

## Context

- D-012 in `docs/development/decisions.md` ends with "The price is that every widget must release what it owns in `ptdl_ui_destroy`." Since T-0032 a widget does so in the `destroy` function of its record (`wdef_t`), which `ptdl_ui_destroy` calls.
- `config.c`, in the function that reads one widget, finds the type with `for(int i = 0; i < 9; i++) if(!strcmp(buf, types[i])) t = i;`. `types[]` is the table of type names in the same file. A tenth name in the table would never be reached, and the layout would be refused with "unknown widget type".
- Step 3 of adding a widget in `docs/development/architecture.md` already names `types[]` of `config.c`; it needs no change.

## Scope

1. `docs/development/decisions.md`, D-012: replace the last sentence by

   ```
   The price is that every widget must release what it owns besides LVGL objects (a timer) in the
   `destroy` function of its record, which `ptdl_ui_destroy` calls.
   ```

   Fit the line breaks to the paragraph.
2. `pi_touch_display_light/src/config.c`: replace the `9` in that loop by the number of elements of `types`, computed with `sizeof`. If `types` is not an array in scope there (a pointer, or declared elsewhere), stop and report.

Nothing else. No changelog line and no version bump: no user can notice it.

## Acceptance criteria

- [x] D-012 names the `destroy` function of the record
- [x] `config.c` has no fixed count of the widget types
- [x] `python3 tools/check.py` passes

## Verification

- `docs/development/decisions.md`, D-012: last sentence replaced as the Scope gives it (the text of the Scope, with the line breaks fitted to the paragraph). Read back: it names the `destroy` function of the record and no longer `ptdl_ui_destroy` as the place to release things.
- `pi_touch_display_light/src/config.c`, loop in `parse_widget`: `i < 9` replaced by `i < sizeof types / sizeof types[0]` (`types` is a local static array in the same function, so `sizeof` applies); `t = (int)i`. The `9` no longer appears.
- `python3 tools/check.py`: PASS build, PASS render (13 pictures), PASS budgets (executable 883 of 1010 KiB, image 19170 of 22000 KiB, peak memory 13824 of 16000 KiB), PASS mock test, PASS YAML files (5 files), PASS editor script, PASS tickets. Exit 0. The build compiles with `-Wall -Wextra` and reported no warnings.
- Not verified: the layout behaviour on the device (no change to output expected; the loop accepts the same nine names). No display or Home Assistant here.

## Log

- 2026-12-29 wolkstein: draft -> ready. Written out by the planner
- 2026-12-29 wolkstein: ready -> in_progress. Branch ticket/T-0048
- 2026-12-29 ticket-builder-small: in_progress -> review. D-012 wording and sizeof loop bound in config.c; check.py passes
- 2026-12-29 wolkstein: finished ticket/T-0048 at 3d528da51f3b33b324afc76c4d2333be8acb3ecb
- 2026-12-29 planner-fable: review -> done. Reviewed by the planner, see Result

## Result

D-012 names the `destroy` function of the record, and the loop over the widget types in `config.c` takes its bound from the table of names. Review by the planner: the diff holds these two changes and nothing else; `python3 tools/check.py --quick` passed in the working tree (the builder ran the full check). All layouts of the check are still accepted, so the nine names are found as before.
