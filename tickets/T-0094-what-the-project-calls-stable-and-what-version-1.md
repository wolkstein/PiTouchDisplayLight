---
id: T-0094
title: What the project calls stable, and what version 1.0 needs
type: docs
state: draft
tier: small
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: []
commits: []
---

## Goal

The project says in writing what it means by "stable" and what has to hold before a version is
called 1.0, so that the word is a statement a user can rely on and not a mood.

## Context

- Asked by the maintainer on 2027-01-01, after the read of the whole code (T-0082) and its fixes.
- `config.yaml` has no `stage`, which Home Assistant takes as stable. So this is about what the
  README and the release notes promise, not about a switch.
- One version running untouched for weeks is not to be expected for now: the project changes
  daily. A criterion of the kind "0.7.6 ran for two weeks" would never be met. The criteria must
  work while development goes on.
- What speaks for stable today: the panel runs in the maintainer's daily use; hold logic, token
  and network access came out sound in T-0082; every change passes ticket, check and review.
- What speaks against saying it yet: T-0082 just found five faults (T-0085 to T-0089) and 25
  smaller points (T-0091); the app is stopped by the host's memory shortage now and then (T-0080,
  cause outside the app); one installation only, on one display and one Pi; the look from outside
  at the security-relevant code (T-0078) has not happened.

## Scope

A proposal, to be decided with the maintainer when this is planned:

**"Stable in daily use"**, a sentence in the README that may be written when all hold:
- No known fault that can switch a load unasked, lose data, send data out, or leave the panel
  dark or deaf. Known smaller faults are listed openly (the issue list or a section of the README).
- The panel has run in daily use for 14 days in a row without such a fault, across versions:
  a new version does not start the count again unless it brings such a fault.
- The open functional tests are done, or what is open is named.
- The sentence says on what it was tried: one installation, which display, which Pi.

**Version 1.0**, in addition:
- A second installation by someone else has run for two weeks, or the README says plainly that
  there is none.
- The points of T-0091 that can lose data or mislead the user are fixed or decided.
- The automatic checks of T-0092 run on GitHub.
- The look from outside of T-0078 has happened, or the README says that it has not.
- The format of `panel.json` and the options is promised to stay readable by later versions.
- A short freeze before it: only fixes for a week.

Where it is written: `README.md`, `docs/PROJECT.md` (State), a decision in `decisions.md`.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Functional test

_None._

## Log

- 2027-01-01 planner-fable: draft written on the maintainer's request.

## Result
