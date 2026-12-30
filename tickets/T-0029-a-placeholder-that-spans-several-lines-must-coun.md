---
id: T-0029
title: A placeholder that spans several lines must count as empty
type: bug
state: done
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [tools/tickets.py]
commits: [9d592b6]
---

## Goal

`filled()` in `tools/tickets.py` decides line by line whether a section still holds the template's placeholder. The normal template's placeholders are italic text over two lines (`_first line` / `second line._`), and neither line alone matches `PLACEHOLDER`, so an untouched section counts as filled and an empty ticket can become `ready`. Found by the builder of T-0023. Make a placeholder that spans several lines count as empty.

## Context

`PLACEHOLDER` matches one line that is empty, `_..._`, an HTML comment or starts with TODO. `filled(text)` is true when any line does not match. It is used for ticket sections, functional test items and session sections. Intended fix: before looking at lines, remove every block that starts with `_` at the beginning of a line and ends with `_` at the end of a line, possibly several lines later, with no blank line inside; then judge what is left as before. Text that only contains an underscore somewhere (a file name like `ptdl_ui_press`) must still count as content, and so must a paragraph in which one phrase is italic.

## Scope

Only what the goal says.

## Acceptance criteria

- [x] A placeholder that spans several lines must count as empty

## Verification

In a `git clone` of the repository in a scratch directory, with the changed file copied over: a ticket fresh from `new` (normal template) is refused `ready` with the messages for goal, context and scope; after filling them in it is accepted; `check` on the real tree still reports no problems (no existing ticket relied on the weakness).

Run in the clone `/tmp/claude-1000/s/510915158381/scratchpad/T-0029` (changed `tools/tickets.py` copied over):
- Fresh ticket from `new` (T-0030 probe), `state ... ready`: refused with goal, acceptance criteria, context, scope and "must name the files to read under context". Before the fix, Goal and Context of the same fresh ticket counted as filled.
- Filled in Goal, Context, Scope, acceptance criteria and `context: [tools/tickets.py]`: `state ... ready` accepted (draft -> ready), `check` 0 problems.
- Probes of `filled()`: two-line italic placeholder -> empty; `ptdl_ui_press` in a sentence -> filled; one italic phrase in a paragraph -> filled; blank line inside the block -> filled; real text after a two-line placeholder -> filled; one-line `_..._` -> empty.
- Real tree: `python3 tools/tickets.py check` -> 29 tickets, 2 sessions, 0 problems (rc 0), with the fix.
Not verified: that no ticket in the real repository relies on the old behaviour beyond what `check` covers (`check` passes, so none fails); the device is not involved.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 ticket-builder-small: ready -> in_progress
- 2026-12-28 ticket-builder-small: in_progress -> review. filled() removes multi-line placeholders; verified in clone
- 2026-12-28 planner-fable: review -> done. Review passed

## Result

Fixed in `filled()`. Reviewed by the planner: diff read, old and new behaviour probed side by side with seven inputs (two-line placeholder now empty; names with underscores, italic phrases and mixed text still count as content).
