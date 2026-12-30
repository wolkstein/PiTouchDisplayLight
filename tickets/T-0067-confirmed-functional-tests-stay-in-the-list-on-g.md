---
id: T-0067
title: Confirmed functional tests stay in the list on GitHub, struck through
type: feature
state: done
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/workflow.md, tools/tickets.py, tools/tickets_github.py, .github/workflows/tests.yaml, tickets/T-0065-the-open-functional-tests-as-a-list-that-can-be.md]
commits: [d36b5bf]
functional_test: confirmed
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

- [x] A ticked item of a pending ticket appears struck through at its place; an open one is unchanged, with its mark and number as before
- [x] Confirmed tickets appear in the folded part; the body for this repository as it is was produced and looked at
- [x] `--from-issue` takes nothing from a struck line, ticked or unticked; `--keep` keeps the ticks of open items as before
- [x] A body beyond the limit, made with stand-in tickets in a throwaway clone, is shortened as described
- [x] `python3 tools/tickets.py check` and `python3 tools/check.py --quick` pass

## Verification

How GitHub renders the body cannot be seen here: only its text was checked.

- The body for this repository (`testplan --github`, 9832 characters) was read: 47 open items with their mark, 11 done ones struck through at their place (also in T-0065, T-0041 and T-0039, which still wait), 6 confirmed tickets in the folded part, last line `18 ticket(s) with 47 open item(s), 11 item(s) done.`
- `testplan` without `--github` prints the same as the tool before the change (`cmp`).
- The rest ran in a throwaway clone outside the repository, `--from-issue` against a local stand-in for GitHub:
  - The body as written, and with every struck line unticked: "Nothing is ticked", clone clean; the next run with `--keep` writes the same body byte for byte.
  - Struck lines with a capital X, CRLF and trailing spaces, an indent, another bullet, the closing `~~` removed, the text edited: nothing read. With only the opening `~~` removed the line is named "the item has changed" and not taken.
  - With both `~~` removed by hand the line is an ordinary mark of an item that is ticked already: "ticked already", nothing changed.
  - `--keep` kept two ticks of open items byte for byte; `--dry-run` changed nothing; the real run ticked exactly these two, and they were struck through in the next body.
  - A pending ticket with all items ticked stayed in the open part and was named in the last line; after `test ... confirmed` it was in the folded part, newest first. `check` found no problem.
  - With 100 stand-in confirmed tickets: 59170 characters, the newest 51 of 106 kept, "55 older confirmed ticket(s) are left out here" as the last line of the folded part, the open part unchanged. At the edge a body of exactly 60000 characters (with its line end) is kept whole.
  - With nothing waiting: `**No functional test is open.** 7 item(s) done.`
- `python3 tools/tickets.py check`: no problem. `python3 tools/check.py --quick`: every step PASS, `touch` skipped by `--quick`. The full `check.py` was not run: the app is not touched, and another tree was using the Docker images.

Not verified: how GitHub renders the struck lines, the checkboxes inside the folded part and the folding itself, and the workflow run with the new body. The workflow file is unchanged.

Choices: "newest" is by ticket number, as in the open part, not by the date of confirmation. The count line is the very last line of the body, after the folded part; the sentence about tickets still to be confirmed stands in it. The first sentence of the body no longer says "still to be done". If the open part alone were longer than 60000 characters, nothing more would be left out.

## Functional test

- [x] After the push, the issue shows the items that were ticked and read back as struck through, at their place
- [x] The folded part "Confirmed" opens on a tablet and lists the tickets with their items
- [x] With struck items in the list: an open item can still be ticked in the issue, and the tick arrives in its ticket when the planner reads the issue back

## Log

- 2026-12-30 planner-fable: functional test none -> pending. Only GitHub shows how it renders
- 2026-12-30 wolkstein: draft -> ready. Asked for by the maintainer; written out by the planner
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0067
- 2026-12-30 ticket-builder: functional test pending -> pending
- 2026-12-30 ticket-builder: in_progress -> review. done items struck through, confirmed tickets folded at the end; tried against a stand-in, rendering on GitHub not seen
- 2026-12-30 wolkstein: finished ticket/T-0067 at 1e8b057a90373b121d1a306be2899c7880f34887
- 2026-12-30 planner-fable: review -> done. Reviewed by the planner: diff read, body looked at
- 2026-12-30 maintainer: functional test, ticked item(s) 1, 2. Reported by the maintainer: the struck items and the folded part with the confirmed tickets look right on GitHub
- 2026-12-30 maintainer: functional test, ticked item(s) 3. The maintainer ticked 20 open items in the issue on 30 Dec while it held struck items; the read-back took all of them. Wording of the item made clearer on the maintainer's comment.
- 2026-12-30 maintainer: functional test pending -> confirmed

## Result

Built by ticket-builder, reviewed by the planner on 30 December 2026: the diff of both tool files read in full; `python3 tools/tickets.py check` run in the working tree; the body for this repository produced and looked at (struck items of T-0065 at their place, six confirmed tickets folded, the count line). The trials against the stand-in (struck lines never read back, limit of 60000 characters, keep) were run by the builder and not repeated; `python3 tools/check.py --quick` was run by the builder only, because a reviewer was using the shared images. Accepted choices: confirmed tickets ordered by number, newest first; the count line last. Known: an item whose text holds `~~` or `</details>` would break how the list looks, not how it is read; if the open part alone grew beyond the limit, the update on GitHub would fail. Not verified: how GitHub renders it; see the functional test.
