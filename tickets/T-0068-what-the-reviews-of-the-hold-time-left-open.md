---
id: T-0068
title: What the reviews of the hold time left open
type: bug
state: draft
tier: small
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: []
commits: []
---

## Goal

The two independent reviews of the hold time (T-0057, T-0064) left small things open that did not belong into those tickets. Collected here on 30 December 2026, to be sorted and decided with the maintainer; each is low in weight, and none lets a button act without a completed hold.

- A rebuild of the panel while a button waits for the answer (a layout save in the editor) forgets the wait; a new full hold within the same ten seconds then sends a second toggle. Reproduced by the reviewer with the scripted finger.
- The wait of a button without a hold time ends with a change of attributes only; a hold on a second button of the same entity can then follow and send a second toggle. Reproduced. Changing it changes what a tap button does (see T-0060, T-0061).
- While one button of an entity waits, a hold on another button of that entity does nothing and shows nothing, so it looks broken for up to ten seconds. Idea: show `...` on every button of the entity.
- A negative hold time is reported as saved as 0, in the editor and the log, without saying that the button now acts on a tap; a value from 0 to below 0.0005 becomes a tap without a word.
- A text such as `"hold": "1.5"` in a layout that was not written by the editor is shown unmarked in the editor while the panel acts on a tap (it is logged).
- Read only, not shown: `lv_evdev.c` of LVGL 9.6.1 ignores `SYN_DROPPED`; if the kernel's queue overflowed during a long stall of the main loop and a release were lost, a finger would count as down until the next touch ends, and a hold could complete. To find out whether this can happen on the device before anything is built.
- The editor's other number fields (price, min, max, decimals, display-off minutes, buttons per row) can still lose a value the browser cannot read, as the hold time did before T-0064 (fits T-0033).

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] What the reviews of the hold time left open

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log
- 2026-12-30 planner-fable: the maintainer saw on the device (0.7.1) that a second finger on
  another button cancels a running hold, and that two fingers on two buttons start nothing. The
  maintainer wants it to stay so: a button for a load acts only on one clear finger. No case of
  the touch check holds this yet; a case with two fingers belongs to this ticket.

## Result

