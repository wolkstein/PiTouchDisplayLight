---
id: T-0065
title: The open functional tests as a list that can be ticked on GitHub, and read back
type: feature
state: done
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/workflow.md, docs/development/architecture.md, tools/tickets.py, .github/workflows/tickets.yaml, CONTRIBUTING.md]
commits: [429d774]
functional_test: pending
---

## Goal

The open functional tests stand on GitHub as a list that can be ticked with one touch, for example on a tablet beside the device, and what was ticked there comes back into the tickets with one command. Asked for by the maintainer on 30 December 2026: such tests are often done away from the computer. The maintainer also wants the list public: it shows other users what has been tried and what has not.

## Context

- `python3 tools/tickets.py testplan` prints every open item of every ticket that waits for a functional test, as Markdown (T-0062); `test T-nnnn tick N` ticks items in a ticket and writes a log entry. Results are recorded in the tickets and nowhere else.
- GitHub renders checkboxes that can be ticked in its web interface only in the body of an issue or pull request, not in a file of the repository. Ticking changes the body. Only the author of an issue, the owner and collaborators can change a body; a stranger can only comment.
- `.github/workflows/tickets.yaml` runs `tools/tickets.py check`. The runners of GitHub Actions have the `gh` command, which works with the `GITHUB_TOKEN` of the run.
- This repository is public, so its issues can be read through `https://api.github.com/repos/<owner>/<repo>/issues` without a token. The template repository that will take this over (T-0058) is private, where reading needs one.
- No personal data in the repository holds for this list too; its items come from the tickets, which are public already. What is read back from GitHub is data from outside: nothing of it is executed or copied into a ticket, apart from which known boxes are ticked.
- `tools/tickets.py` uses the standard library only.

## Scope

1. `tools/tickets.py testplan --github [--keep FILE]`: the test plan as the body of the issue. A first paragraph that says what the list is, that it is generated, and that ticking is all there is to do. Every item carries a stable mark that names its ticket and number, for example `- [ ] **T-0057.3** text`. With `--keep FILE` (a former body of the issue), an item that is ticked in FILE and still open in its ticket is written ticked, so that a push between ticking and reading back loses nothing.
2. A workflow `.github/workflows/tests.yaml`, on pushes to `main` that change `tickets/**` or the tool, and by hand (`workflow_dispatch`): it finds the open issue with the label `functional-tests` written by `github-actions[bot]`, or creates it (title "Functional tests", the label created if missing), and replaces its body with the output of `testplan --github --keep <its present body>`. Permissions: `contents: read`, `issues: write`, nothing else. When no test is open, the body says so; the issue stays open.
3. `python3 tools/tickets.py testplan --from-issue [--dry-run]`: reads that issue (repository from the URL of the remote `origin`; label and author as above; a token from the environment variable `GITHUB_TOKEN` is sent when it is set, otherwise none), and for every mark that is ticked there and open in its ticket does what `test T-nnnn tick N` does, with the log note "ticked on GitHub". It prints what it ticked, which tickets are now complete (with the `test T-nnnn confirmed` command, which it does not run), and every mark it did not know or that was ticked already. `--dry-run` only prints. A ticket held by a working tree is skipped and named. It commits nothing.
   - What is read is treated as data: only lines that match the exact form of a mark are used; everything else in the body is ignored. No issue found, more than one, a wrong author, or no network: a clear message and exit code 1, nothing changed.
4. `docs/development/workflow.md` under "Functional test" (the round can be done on GitHub; how to read it back), `architecture.md` (the workflow in the table of the repository layout), `CONTRIBUTING.md` in one sentence where it fits (the list is public and shows what has been tried).
5. Added at the review: a mark is a position, so a tick could land on another item when the items of a ticket were changed between writing the list and reading it. A tick therefore counts, in `--keep` and in `--from-issue`, only when the text of the line after its mark equals the text of that item in the ticket as the list would write it now; otherwise it is not taken and the mark is named with "the item has changed since the list was written". And the workflow does nothing when it is run by hand from a branch other than `main`.

Not in scope: remarks per item from GitHub; unticking; closing the issue; comments on it; the template repository.

## Acceptance criteria

- [x] `testplan --github` lists the same items as `testplan`, each with its mark; `--keep` keeps a tick for an item that is still open and drops one for an item that is gone
- [x] `testplan --from-issue`, tried against a body served locally or given as a stand-in (no request to GitHub that changes anything, and no issue created by the builder): ticks the right items, logs them, skips unknown marks and says so; `--dry-run` changes nothing; each error case gives its message and changes nothing
- [x] A body with hostile content (other checkboxes, a mark for a ticket that does not exist, text that looks like a command) changes nothing but the known items
- [x] The workflow file is valid YAML with only the two permissions; what could not be run without GitHub is named
- [x] A tick whose line no longer matches the item's text is not taken, in `--keep` and in `--from-issue`, and is named
- [x] `python3 tools/tickets.py check` and `python3 tools/check.py --quick` pass

## Verification

Run in a throwaway clone outside the repository, so that no ticket here was ticked by a trial.

- `testplan` prints the same as before the change (diff against the tool of `HEAD` before it). `testplan --github` has the same 46 items, each with its mark (compared item by item). `--keep` with a former body with CRLF line ends: the tick of an open item stayed, marks of a gone item and a gone ticket were dropped. A missing FILE, `--keep` or `--dry-run` without their option and `--github` with `--from-issue` are refused.
- `testplan --from-issue` against a local stand-in (a small HTTP server; the tool's API address was replaced by the harness, the repository holds no test switch): `--dry-run` left the clone clean; the real run ticked the three known items of the three tickets, with log entries "ticked on GitHub"; a second run said "ticked already" for them and changed nothing. A ticket held by a working tree was skipped and named, one not waiting for a test was left alone. A ticket the check refuses (title too long) was named and left as it was, the others were ticked, exit 1.
- Hostile body (mark inside a line, indented, other bullet, not bold, leading zero, item 0 and 99, ticket T-9999, shell text, `tickets.py` commands, a numbered checkbox, a script tag): only the exact marks of known items had an effect; no command ran; nothing of the body is printed.
- Error cases, each with its message, exit 1 and a clean clone: no issue, only a pull request, wrong author, two issues, HTTP 404, 403 and 500, an answer that is not JSON or of another shape, no connection, a name that does not resolve, no remote `origin`, a remote not on github.com. A `GITHUB_TOKEN` (a dummy) is sent when set and not otherwise, and is not printed when it is invalid.
- Against the real API, read only, without a token: `--from-issue --dry-run` answered "no open issue with the label"; a list request on a public repository showed the author login `github-actions[bot]` with the `creator=` filter.
- Workflow: `tests.yaml` parses (PyYAML, and the YAML step of `check.py`), permissions `contents: read` and `issues: write`. Its script passed `bash -n` and ran under `bash -e` against a fake `gh`: creates the issue, updates it keeping a tick, stops on two issues, goes on when the label exists, writes "No functional test is open".
- `python3 tools/check.py --quick`: all steps PASS. `python3 tools/tickets.py check`: no problem.

Not run: the workflow on GitHub (the trigger and its path filter, the permissions of the token, whether the real `gh` takes these calls, label and issue creation); reading a real issue with ticks, also from a private repository with a token; ticking in the web interface. The functional test below covers the first and third.

Choices:

- The GitHub part is `tools/tickets_github.py` (179 lines); in `tickets.py` it would not have fitted under its limit of 1300 lines (now 1264).
- The workflow uses `gh api` for the issue, the same list request as the tool, and a `concurrency` group so that two pushes cannot create two issues. `testplan --from-issue` also takes `--who`.

Added after the review (Scope 5), tried the same way, with bodies made from the list the tool writes:

- Comparison: the text after the mark must be exactly the item's text (continuation lines joined, as the list writes it). Only whitespace at the two ends of the line's text is ignored (the space after the mark, a carriage return, trailing spaces); inner spaces and case count. Where a mark stands on several lines, one line with the right text is enough.
- Hostile body: a genuine tick with CRLF and trailing spaces was taken; known marks with invented, extended, shortened, upper-case, doubled-space or missing text and with the text of another item were named and not taken, by `--from-issue` (dry and real) and by `--keep`; unknown ticket and item as before; no command ran.
- Items changed after the list was written (two swapped, one inserted before three others): none of the five ticks was taken, all five were named, also when one of the numbers had been ticked in its ticket meanwhile. With the tickets unchanged `--keep` returned the ticked body byte for byte and named nothing; after reading back nothing is named either.
- `--keep` names on stderr (the body is stdout), so in the workflow the names are in the run's log and not in the issue; seen with the fake `gh`. A mark whose number no longer exists is dropped there without a message, as before; `--from-issue` calls it unknown.
- The workflow job has `if: github.ref == 'refs/heads/main'`. The YAML parses; whether GitHub skips the job on another branch was not run.

Limits, not changed here:

- An item reworded after the list was written loses its tick and has to be ticked again.
- A box ticked in the few seconds between the workflow reading and writing the body is lost.

## Functional test

- [x] After the push, the issue "Functional tests" appears on GitHub with all open items, each with its mark
- [x] Ticking an item on a tablet works with one touch and stays after reloading the page
- [ ] Items ticked in the issue are ticked in the tickets after the planner has read them back; after the next push the issue shows these items struck through (T-0067)
- [x] A push between ticking and reading back does not untick what was ticked

## Log

- 2026-12-30 planner-fable: functional test none -> pending. The workflow and the issue exist only on GitHub
- 2026-12-30 wolkstein: draft -> ready. Confirmed by the maintainer: public is wanted; written out by the planner
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0065
- 2026-12-30 ticket-builder: in_progress -> review. testplan --github, --keep, --from-issue and the workflow tests.yaml; tried against stand-ins, the workflow never ran on GitHub
- 2026-12-30 planner-fable: review -> in_progress. Review by the planner: good work; one addition before it is accepted, point 5 of the Scope (a tick counts only when the item's text is unchanged; the workflow only for main)
- 2026-12-30 ticket-builder: in_progress -> review. a tick counts only when the item's text is unchanged; the workflow job runs for main only
- 2026-12-30 wolkstein: finished ticket/T-0065 at fdd7da0b60c02bbcbf08ea16e6fe561ab2407d70
- 2026-12-30 planner-fable: review -> done. Reviewed by the planner: code read, checks run, one addition asked for and built
- 2026-12-30 maintainer: functional test, ticked item(s) 1. ticked on GitHub
- 2026-12-30 maintainer: functional test, ticked item(s) 2. ticked on GitHub
- 2026-12-30 maintainer: functional test, ticked item(s) 4. ticked on GitHub

## Result

Built by ticket-builder, reviewed by the planner on 30 December 2026: `tools/tickets_github.py` read in full, the changes to `tools/tickets.py` and the workflow read; sent back once for point 5 (a tick counts only when the item's text is unchanged), then the addition read; `python3 tools/tickets.py check` and `python3 tools/check.py --quick` run in the working tree, both pass; `testplan --github` and a read-only `testplan --from-issue --dry-run` against GitHub run by the planner (answer: no such issue yet, nothing changed). The trials with stand-ins (keep, read back, hostile bodies, error cases, the workflow script against a fake `gh`) were run by the builder and not repeated. Known and accepted: a tick that `--keep` drops because the item changed is named only in the log of the workflow run; a box ticked in the seconds while the workflow rewrites the body is lost; closing the issue makes the next run create a new one. Never run: the workflow on GitHub; see the functional test.
