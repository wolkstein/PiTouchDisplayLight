---
id: T-0022
title: Track what still has to be tried on the device
type: chore
state: ready
tier: standard
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [tools/tickets.py, docs/development/workflow.md, docs/development/builder.md, docs/development/reviewer.md]
commits: []
---

## Goal

Much of this project can only be confirmed on the real display. Today a ticket is `done` while its Verification text says that part of it was never tried on the device, and nobody sees the sum of these open checks. Make them a tracked state, so that the maintainer gets a list of what to try.

## Context

Tickets are Markdown files with a small front matter, parsed and checked by `tools/tickets.py` (class `Doc`, function `check_ticket`). `done` is final by design; a pending device check must not reopen a ticket, it is a second, independent piece of information.

The done tickets that name something not confirmed on the device, as of 28 December 2026: T-0005 (tap on the dark display), T-0006 (place name with a real entity), T-0007 (start failures after a Home Assistant restart), T-0010 (fallback after ten seconds), T-0011 (forced exit path), T-0013 (warning for measurement sources, state across a restart), T-0014 (memory use).

## Scope

- A front matter key `device_check` with the values `none` (default when the key is absent), `pending`, `confirmed`.
- A section `## Device check` that lists what the maintainer has to try, one checklist item each. Required and non-empty when `device_check` is `pending` or `confirmed`; all items ticked when `confirmed`. The section is optional otherwise, and existing tickets without it stay valid.
- `status` lists the tickets with `device_check: pending` under a heading of their own, and `list --device` shows them with their open items.
- A command `device T-nnnn confirmed|pending [-m note] [--who NAME]` that sets the key, writes a log entry and refuses `confirmed` while items are unticked.
- The template of `new` gets the section with a one-line hint.
- Set `pending` and write the section for the seven tickets named under Context, taking the items from their Verification text. Do not change anything else in them.
- Document it in workflow.md (states), builder.md (the builder fills the section) and reviewer.md.

Not in scope: any change to the meaning of `done`.

## Acceptance criteria

- [ ] A ticket can be done with `device_check: pending`, and the check accepts it
- [ ] `confirmed` is refused while an item of the Device check section is unticked
- [ ] `status` shows the tickets that wait for a try on the device
- [ ] The seven tickets named in the context carry their open device checks
- [ ] Tickets without the key or the section are still valid
- [ ] `python3 tools/tickets.py check` passes

## Verification

Run the commands in a throwaway copy of the repository (copy the tree, `git init`, commit) so that experiments do not touch the real tickets; then apply the real changes and run `python3 tools/tickets.py check` and `status`.

## Log

- 2026-12-28 planner-fable: draft -> ready

## Result

