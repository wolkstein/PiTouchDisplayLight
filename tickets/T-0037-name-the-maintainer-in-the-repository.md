---
id: T-0037
title: Name the maintainer in the repository
type: docs
state: done
tier: small
created: 2026-12-28
updated: 2027-01-01
depends: []
context: [README.md, CONTRIBUTING.md, repository.yaml, docs/development/decisions.md]
commits: [5de909e]
---

## Goal

Now that the community can take part, the repository should say who maintains it. The maintainer gave the name as it should appear on 28 December 2026: Michael Wolkstein (aka Wolke), with a link to the GitHub profile and without an e-mail address.

## Context

README and CONTRIBUTING name no person; `repository.yaml`, which Home Assistant reads for the app store, has an optional `maintainer` field. The licence decision of the same day (T-0036) and its reason are to be recorded in the decisions record along the way.

## Scope

A Maintainer section in README and CONTRIBUTING, `maintainer:` in `repository.yaml`, entry D-025 in `docs/development/decisions.md`. No e-mail address anywhere.

## Acceptance criteria

- [x] README, CONTRIBUTING and repository.yaml name the maintainer, without an e-mail address
- [x] The licence decision is entry D-025 of the decisions record

## Verification

`repository.yaml` parsed with yq; `python3 tools/tickets.py check` passes. Not verified: how Home Assistant shows the maintainer field in its app store.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 planner-fable: ready -> in_progress. Built by the planner at the maintainer's request
- 2026-12-28 planner-fable: in_progress -> review. Waits for the maintainer
- 2027-01-01 wolkstein: review -> done

## Review

By the maintainer on 2027-01-01, since the planner built it: he confirms his name as the repository
has it, Michael Wolkstein (aka Wolke). The planner looked again before closing: `README.md`,
`CONTRIBUTING.md` and `repository.yaml` name him without an e-mail address, and D-025 is in the
decisions record.

## Result

The maintainer is named in `README.md`, `CONTRIBUTING.md` and `repository.yaml`; the licence decision
is D-025.
