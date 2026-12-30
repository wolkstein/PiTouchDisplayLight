---
id: T-0070
title: The README tells a first reader what the app can do and how the project is built
type: docs
state: in_progress
tier: small
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [README.md, CONTRIBUTING.md, docs/development/workflow.md, pi_touch_display_light/DOCS.md]
commits: []
---

## Goal

Someone who looks for a panel like this, or an AI that researches for them, usually reads only
the front page of the repository on GitHub: the README and the short description beside it. A
search does not open `docs/`. Today that page does not say enough to decide whether the project
is worth a closer look: it lacks a feature added on 30 December 2026, and it describes the way
of working in two lines. The README gets what such a reader needs, and stays short.

## Context

Seen on 30 December 2026:

- `README.md` (79 lines), "Features": no word of the hold time for switches and buttons (0.7.0).
- "Development": two lines, "developed with tickets, planned sessions and reviews, by people and
  AI agents alike", with links to `docs/PROJECT.md` and `CONTRIBUTING.md`. Nothing on: what is
  checked automatically, the independent review, the functional tests on the device and their
  public list (the issue "Functional tests" with the label `functional-tests`).
- No line says on which hardware the app is known to run (one Raspberry Pi 5 with the Touch
  Display 2).
- On GitHub the short description reads "Simple HAOS APP for 7" RPI Touch Display 2 using
  Framebuffer" (the app draws through DRM/KMS, not the framebuffer) and no topics are set. Only
  the maintainer can change these; the ticket proposes the texts.
- The maintainer does not want the front page overloaded.

## Scope

1. "Features": one line for the hold time (a button can ask for a hold of up to 5 s before it
   acts, with a bar that shows the progress), with the link to `DOCS.md`.
2. A short part "Status" or a line near the top: the version series, the hardware it is tested
   on, and that other displays are untried.
3. "Development" becomes "How this project is built", at most about ten lines: every change is a
   ticket in `tickets/`; an AI planner writes tickets and AI builders of three tiers build them;
   nothing is done without a review, and changes that could switch a load get an independent
   one; `tools/check.py` runs on every push (build, rendered pictures, size limits, a mock Home
   Assistant, scripted touches, rules); what needs the real device is a functional test by the
   maintainer, listed openly in the issue "Functional tests". Links to
   `docs/development/workflow.md` and to the issue list by label. The docker lines stay.
4. In the ticket's result: a proposed short description and topics for the maintainer to set on
   GitHub.

Facts to use, each checked by the planner on 30 December 2026 (do not add claims beyond them):

- Hold time: option `hold` for `switch` widgets and footer buttons, 0 to 5 seconds; a bar on the
  button grows while the finger stays; lifting the finger, sliding off, or a change of the
  entity's state cancels. `pi_touch_display_light/DOCS.md` has a section "Hold time".
- Tested hardware: one Raspberry Pi 5 with the Raspberry Pi Touch Display 2 (720x1280), on Home
  Assistant OS. Nothing else has been tried.
- The roles and the tiers are in `docs/development/workflow.md` ("Roles", "Tiers", "Review",
  "Functional test"). The builders' tiers are small, standard and complex.
- `python3 tools/check.py` has the steps build, render, budgets, mock test, touch, YAML files,
  editor script, rules, tickets; the workflows in `.github/workflows/` run it on a push.
- The list of open functional tests is the issue with the label `functional-tests`; link it as
  `https://github.com/wolkstein/PiTouchDisplayLight/issues?q=label%3Afunctional-tests`.
  Confirmed items stay in it, struck through.
- Write "AI agents" and "Claude Code" where a tool is named; name no model versions, they change.

Only `README.md` changes. No version bump and no CHANGELOG line: nothing in the app changes.
Wrap lines as the file does. Keep the docker block and everything below "Maintainer" as it is.

Not part of it: a website (GitHub Pages) for the documentation; that is a decision of its own.

## Acceptance criteria

- [ ] The README names the hold time, the tested hardware, and the way of working as in Scope 3
- [ ] Every statement in the new text is true of the repository as it is (commands and files exist)
- [ ] The README grows by no more than about 20 lines
- [ ] `python3 tools/tickets.py check` passes

## Verification

Every relative link in the README points to a file that exists (list them and check with `ls`);
`python3 tools/tickets.py check`; `git diff --stat` shows only `README.md` and the ticket.
After the work: what was actually run.

## Functional test

_None: nothing on the device changes._

## Log

- 2026-12-30 planner-fable: drafted on the maintainer's question whether the README was brought
  up to date with the day's changes (it was not) and how a search from outside can learn how
  the project is built.
- 2026-12-30 planner-fable: draft -> ready
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0070

## Result
