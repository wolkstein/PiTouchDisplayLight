---
id: T-0067
title: Confirmed functional tests stay in the list on GitHub, struck through
type: feature
state: in_progress
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/workflow.md, tools/tickets.py, tools/tickets_github.py, .github/workflows/tests.yaml, tickets/T-0065-the-open-functional-tests-as-a-list-that-can-be.md]
commits: []
functional_test: pending
---

## Goal

A functional test that was ticked on GitHub and read back into its ticket does not vanish from the issue: it stays where it was, shown as done, so that the issue keeps the record of what was tried. Asked for by the maintainer on 30 December 2026, after the first use of the list (T-0065): the list is public and is also a sign of quality for other users, who see there what works.

## Context

- `tools/tickets_github.py` writes the body of the issue (`body`) from the open items of the tickets that wait for a functional test (`open_tests` in `tools/tickets.py`); an item that is ticked in its ticket is left out, and a ticket whose items are all ticked is named only in the last line. `ticked_marks` reads a ticked line of the exact form `- [x] **T-nnnn.n** text` from the issue, and a tick counts only when the text is still that of the item.
- GitHub cannot show a checkbox that is disabled or grey. Markdown it renders in an issue: `~~text~~` struck through, `<details><summary>...</summary> ... </details>` folded.
- The body of an issue may hold 65536 characters. Today the list has about 46 items and 9000 characters.
- A ticket's log holds a line for every tick, written by the tool: `- 2026-12-30 NAME: functional test, ticked item(s) 1, 2. NOTE`, and for the confirmation `functional test pending -> confirmed`. Items ticked by hand before T-0062 have no such line.

## Scope

1. In the body, under the heading of its ticket and at its place among the items, an item that is ticked in its ticket is written as done: `- [x] ~~**T-nnnn.n** text~~`. Such a line is not of the form `ticked_marks` reads, so it is never read back; show that this holds, also when someone unticks it on GitHub (the next run writes it ticked again).
2. A ticket whose functional test is `confirmed` stays in the list, all its items written as done, in a folded part at the end: `<details><summary>Confirmed: N tickets</summary>`, newest first, each with its id and title and its items. The sentence "All items ticked, still to be confirmed" keeps naming tickets that are `pending` with every item ticked; they stay in the open part.
3. The first paragraph of the body says in one more sentence what struck through means: tried and recorded in the tickets.
4. The last line counts open and done items.
5. When the body would exceed 60000 characters, the oldest confirmed tickets are left out of the folded part, and its last line says how many.
6. `docs/development/workflow.md` under "Functional test": one or two sentences.

Not in scope: dates or names of who ticked; remarks; a file in the repository with the same record; changing `testplan` without `--github`.

## Acceptance criteria

- [ ] A ticked item of a pending ticket appears struck through at its place; an open one is unchanged, with its mark and number as before
- [ ] Confirmed tickets appear in the folded part; the body for this repository as it is was produced and looked at
- [ ] `--from-issue` takes nothing from a struck line, ticked or unticked; `--keep` keeps the ticks of open items as before
- [ ] A body beyond the limit, made with stand-in tickets in a throwaway clone, is shortened as described
- [ ] `python3 tools/tickets.py check` and `python3 tools/check.py --quick` pass

## Verification

_To be filled in after the work. How GitHub renders the body cannot be seen here: say what was checked without it._

## Functional test

- [ ] After the push, the issue shows the items that were ticked and read back as struck through, at their place
- [ ] The folded part "Confirmed" opens on a tablet and lists the tickets with their items
- [ ] Ticking an open item still works, and `testplan --from-issue` takes it

## Log

- 2026-12-30 planner-fable: functional test none -> pending. Only GitHub shows how it renders
- 2026-12-30 wolkstein: draft -> ready. Asked for by the maintainer; written out by the planner
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0067

## Result

