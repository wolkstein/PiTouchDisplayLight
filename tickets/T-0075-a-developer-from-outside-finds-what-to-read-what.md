---
id: T-0075
title: A developer from outside finds what to read, what to install and how to contribute
type: docs
state: done
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [CONTRIBUTING.md, CLAUDE.md, docs/development/workflow.md, docs/development/building.md, docs/development/first-session.md, docs/development/architecture.md]
commits: [27e81fc]
functional_test: pending
---

## Goal

A developer who is not the maintainer should find in the repository what to read first, what
has to be installed, and how a contribution gets in. Remarks of an outside reader, given to the
planner by the maintainer on 30 December 2026; each was checked against the repository and is
true.

## Context

- `CONTRIBUTING.md` lists three documents to read (`PROJECT.md`, `workflow.md`,
  `architecture.md`). `docs/development/building.md`, which says how to build and check, is
  not among them; it is linked only from `architecture.md` and `CLAUDE.md`.
- What must be installed stands deep in `building.md` (below the table of the steps of
  `tools/check.py`): Docker on Linux, Python 3.8 or newer, the network for the YAML step.
  Nothing is said about macOS or Windows. Known: the maintainer works on Windows inside WSL;
  the check needs Docker on Linux because its containers use the host network; macOS is untried.
  `docs/development/first-session.md` (T-0072) has a table of what must be installed, for a
  session with Claude Code.
- The way of working is written for the maintainer with AI agents. `workflow.md`, "For
  contributors without Claude Code", is one sentence. Not answered anywhere: whether an outside
  contributor needs a ticket for a typo, has to open a session, and who sets tier and review.
- `.github/` holds only `workflows/`: no templates for issues or pull requests. A template
  would show the rule "no entity names, places or raw logs of a private installation" where a
  report is written.

## Scope

1. `CONTRIBUTING.md`: `building.md` in the list of documents to read.
2. `building.md`: a short part "What you need" at its top (Docker on Linux, Python 3.8 or
   newer with the standard library only, the network; Windows through WSL; macOS untried).
3. `CONTRIBUTING.md` (a part "How a contribution gets in") and `workflow.md` ("For contributors
   without Claude Code", which may get a better heading), as decided by the maintainer on
   30 December 2026:
   - A pull request for a typo or a single sentence needs no ticket from its author. The
     maintainer writes a quick ticket when taking it over, so that in `main` nothing is without
     a ticket.
   - Anything larger starts with an issue or a ticket, so that the idea is checked against the
     project rules before work is done.
   - Sessions are the maintainer's sittings. A contributor may use them, with or without an AI,
     and is not asked to; that is the contributor's own choice.
   - Tier and kind of review are set by the maintainer or the planner, not by the contributor.
   - Whatever the way: before it is merged the change passes the checks
     (`python3 tools/tickets.py check`, and `python3 tools/check.py` for a change to the app or
     the tools), and it is reviewed by someone other than its author.
4. `.github/ISSUE_TEMPLATE/` (a fault, an idea) and `.github/pull_request_template.md`, short,
   each with the privacy rule and, for a fault, the version and the log lines that concern the
   display. `architecture.md` names them.

Not part of it: how to test a build on one's own hardware (T-0076).

## Acceptance criteria

- [x] `CONTRIBUTING.md` lists `building.md` among the documents to read
- [x] `building.md` begins with a short part "What you need": Docker on Linux, Python 3.8 or newer with the standard library only, the network; Windows through WSL; macOS untried. The sentence further down that named these is shortened to a reference, not repeated
- [x] `CONTRIBUTING.md` and `workflow.md` state the five rules of Scope 3, in the same sense in both, without contradicting any other sentence of the two documents or of `CLAUDE.md`
- [x] `.github/ISSUE_TEMPLATE/` holds one template for a fault and one for an idea, and `.github/pull_request_template.md` exists; each is short and carries the privacy rule; the fault template asks for the app's version and only the log lines that concern the display
- [x] `docs/development/architecture.md` names the templates
- [x] `python3 tools/check.py --quick` passes (the YAML step reads only the files it lists; say in Verification whether it covers the templates)

## Verification

`python3 tools/tickets.py check`, `python3 tools/check.py --quick`; the front matter of each
template parses as YAML (show how you checked); every link in the changed documents points to a
file that exists. After the work: what was run and what was not verified. Not verifiable here:
how GitHub shows the templates.

After the work (30 December 2026):

- `python3 tools/tickets.py check`: 0 problems. `python3 tools/check.py --quick`: every step PASS,
  `touch` skipped by `--quick`. No file of the app changed; the images were not rebuilt.
- The YAML step of `check.py` does not cover the templates: it reads `*.yaml` in the root, the app
  folder and `.github/workflows`. The front matter of `fault.md` and `idea.md` was parsed with
  `yq --front-matter=extract` in an `alpine:3.22` container, without error. The pull request
  template has no front matter.
- Links: a script checked that each Markdown link in the four changed documents and the three
  templates points to a file in the working tree (the full `github.com/.../blob/main/` links of the
  templates by their path). Not checked: the link to the maintainer's GitHub profile.
- Not verified: how GitHub shows the templates and whether it offers them (they apply after a push
  to `main`). macOS and a fresh Windows installation were not tried.

## Functional test

- [x] "New issue" on GitHub offers the two templates, and each shows the privacy rule
- [ ] A new pull request shows the template text

## Log

- 2026-12-30 planner-fable: drafted. Open for the maintainer: the rule for small outside
  contributions. Planner's proposal: a pull request for a typo or one sentence needs no ticket
  from its author; the maintainer writes a quick ticket when taking it over, so that the rule
  "nothing without a ticket" holds in `main`. Anything larger starts with an issue or a ticket.
  Sessions are the maintainer's sittings and are not asked of a contributor. Tier and kind of
  review are set by the maintainer or the planner.
- 2026-12-30 maintainer: the planner's proposal is taken as it is. Sessions are not expected of
  a contributor and are their own choice; what counts is that the checks pass afterwards.
- 2026-12-30 planner-fable: functional test none -> pending
- 2026-12-30 planner-fable: draft -> ready
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0075
- 2026-12-30 ticket-builder: in_progress -> review. reading list, What you need, rules for outside contributions, issue and PR templates
- 2026-12-30 ticket-builder: functional test pending -> pending
- 2026-12-30 wolkstein: finished ticket/T-0075 at fc1b266b44ec69049f6b0c7ac61b3d502ea2c3a4
- 2026-12-30 planner-fable: review, accept. Read every changed line: the five rules read the same
  in `CONTRIBUTING.md` and `workflow.md`; `building.md` no longer claims that nothing has to be
  installed. `python3 tools/tickets.py check` on the squashed change passes; the builder ran
  `check.py --quick`. Judged, from the builder's report: `CLAUDE.md` ("nothing is built without
  a ticket, however small") and `first-session.md` stay as they are. They speak to a session
  with Claude Code, where a ticket costs the contributor nothing; the rule for outside
  contributions says what is asked of a person, and "may use them" covers the rest. Left open:
  who adds the changelog line and the version when a typo in a text users see is taken over;
  by the rule for quick tickets that is the maintainer.
- 2026-12-30 planner-fable: review -> done
- 2026-12-30 maintainer: functional test, ticked item(s) 1. Seen on GitHub: 'New issue' offers Fault, Idea and a blank issue; the opened template carries the bold line on what is public.

## Result

`building.md` is in the reading list of `CONTRIBUTING.md` and begins with "What you need". The five
rules for contributions from outside are in `CONTRIBUTING.md` and `workflow.md`; sentences of the two
that spoke of everyone (the "In short" list, the intro of "Sessions", "A person working alone") were
fitted to them. Two issue templates and a pull request template were added and named in
`architecture.md`.
