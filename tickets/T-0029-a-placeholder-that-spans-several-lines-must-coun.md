---
id: T-0029
title: A placeholder that spans several lines must count as empty
type: bug
state: ready
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [tools/tickets.py]
commits: []
---

## Goal

`filled()` in `tools/tickets.py` decides line by line whether a section still holds the template's placeholder. The normal template's placeholders are italic text over two lines (`_first line` / `second line._`), and neither line alone matches `PLACEHOLDER`, so an untouched section counts as filled and an empty ticket can become `ready`. Found by the builder of T-0023. Make a placeholder that spans several lines count as empty.

## Context

`PLACEHOLDER` matches one line that is empty, `_..._`, an HTML comment or starts with TODO. `filled(text)` is true when any line does not match. It is used for ticket sections, device check items and session sections. Intended fix: before looking at lines, remove every block that starts with `_` at the beginning of a line and ends with `_` at the end of a line, possibly several lines later, with no blank line inside; then judge what is left as before. Text that only contains an underscore somewhere (a file name like `ptdl_ui_press`) must still count as content, and so must a paragraph in which one phrase is italic.

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] A placeholder that spans several lines must count as empty

## Verification

In a `git clone` of the repository in a scratch directory, with the changed file copied over: a ticket fresh from `new` (normal template) is refused `ready` with the messages for goal, context and scope; after filling them in it is accepted; `check` on the real tree still reports no problems (no existing ticket relied on the weakness).

## Log

- 2026-12-28 planner-fable: draft -> ready

## Result

