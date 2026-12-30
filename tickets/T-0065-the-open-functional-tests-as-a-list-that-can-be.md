---
id: T-0065
title: The open functional tests as a list that can be ticked on GitHub, and read back
type: feature
state: in_progress
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [docs/PROJECT.md, docs/development/workflow.md, docs/development/architecture.md, tools/tickets.py, .github/workflows/tickets.yaml, CONTRIBUTING.md]
commits: []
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

Not in scope: remarks per item from GitHub; unticking; closing the issue; comments on it; the template repository.

## Acceptance criteria

- [ ] `testplan --github` lists the same items as `testplan`, each with its mark; `--keep` keeps a tick for an item that is still open and drops one for an item that is gone
- [ ] `testplan --from-issue`, tried against a body served locally or given as a stand-in (no request to GitHub that changes anything, and no issue created by the builder): ticks the right items, logs them, skips unknown marks and says so; `--dry-run` changes nothing; each error case gives its message and changes nothing
- [ ] A body with hostile content (other checkboxes, a mark for a ticket that does not exist, text that looks like a command) changes nothing but the known items
- [ ] The workflow file is valid YAML with only the two permissions; what could not be run without GitHub is named
- [ ] `python3 tools/tickets.py check` and `python3 tools/check.py --quick` pass

## Verification

_To be filled in after the work. The workflow itself runs only on GitHub after the maintainer pushes: say what was checked without it._

## Functional test

- [ ] After the push, the issue "Functional tests" appears on GitHub with all open items, each with its mark
- [ ] Ticking an item on a tablet works with one touch and stays after reloading the page
- [ ] `python3 tools/tickets.py testplan --from-issue` ticks the same items in the tickets; after the commit and push the issue shows them no more
- [ ] A push between ticking and reading back does not untick what was ticked

## Log

- 2026-12-30 planner-fable: functional test none -> pending. The workflow and the issue exist only on GitHub
- 2026-12-30 wolkstein: draft -> ready. Confirmed by the maintainer: public is wanted; written out by the planner
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0065

## Result

