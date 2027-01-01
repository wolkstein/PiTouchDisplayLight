---
id: T-0082
title: A read of the whole code for faults
type: investigation
state: done
tier: complex
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/architecture.md, docs/development/reviewer.md]
commits: [98fe5f3]
---

## Goal

The maintainer asks, on 1 January 2027, for one read of the whole code while it is still small
(about 4200 lines of C and the editor's one file): is anything conspicuous, is there a fault that
the reviews of single tickets did not see because each looked at one change only.

## Context

- Every change so far was reviewed as a change. Nobody has read the program as a whole since it
  grew from one file to its modules.
- This is not the outside look of T-0078: the readers here are models of the same family as the
  builders. It finds what a fresh read finds; it does not replace T-0078.
- What to look for is the list under "Correct" in `docs/development/reviewer.md`, and the traps in
  `docs/development/architecture.md`, "Things that are easy to get wrong".

## Scope

1. Three readers, each with a part of the code and no knowledge of the tickets: (a) `main.c`,
   `ha.c`, `ws.c`; (b) `web.c`, `config.c`, `places.c`, `web/editor.html`; (c) `ui.c`, every
   `ui_*.c`, `integrations/`. Each reports findings with file and line, the input or state that
   leads to the fault, and how sure it is. Style is not a finding.
2. The planner checks every finding against the code before it counts, and sorts: a fault (a ticket
   each, or one for several small ones), a doubt to be tried, not a fault (with the reason).
3. Nothing is changed in the code by this ticket.

## Acceptance criteria

- [x] Every source file of the app was read by a reader
- [x] Every finding is checked by the planner and sorted, with the reason
- [x] Each fault has a ticket

## Verification

Three readers (general agents on the planner's model, without knowledge of the tickets) read, in
full: `main.c`, `ha.c`, `ws.c`, `ptdl.h`; `web.c`, `config.c`, `places.c`, `web/editor.html`; `ui.c`,
`ui_common.h`, every `ui_*.c`, `test.c`, `png_out.c`, `lv_conf.h` and the integration. Of the small
headers `ui_<name>.h` (nine lines, one record each) two were opened. The third reader tried three
findings with the scripted finger in demo mode; nothing else was run. The planner read the named
lines of every finding that became a fault and found each as described.

Faults, each with its ticket:

| Finding | Where | Ticket |
|---|---|---|
| The clock wraps after 49.7 days: no reconnect, floods of statistics requests and of `Alive:` lines | `ha.c` (`next_try_ms`, `energy_next_ms`), `main.c` (`next_beat`) | T-0085 |
| A price set by a tap is saved one tap late (reproduced) | `ui_trip.c`, `trip_price` | T-0086 |
| A failed switch-on leaves the panel dark and deaf | `main.c`, `screen_power` and its caller | T-0087 |
| Touches pass through the places detail (reproduced); pointers to deleted labels; a category stuck on loading | `ui_places.c`, `places.c` (`start`) | T-0088 |
| The editor drops the position entity of a places widget; a failed load looks like an empty layout; a long tab name splits | `web/editor.html`, `config.c` (`tab_index`) | T-0089 |
| A layout without an entity may subscribe to everything; the other side is not checked | `ha.c`, `subscribe_all` | T-0090 (draft) |

Doubts, things to try and hardening, 25 points: T-0091 (draft), each with where it is.

Found sound, with what was checked: the parsing of WebSocket frames; the connect thread and its
mutex; the reload of the layout, also with a finger down; the signal handlers; the fixed tables;
the Supervisor token (read once, sent only in the login message, in no log and no file); the
request parsing of the HTTP server and its check of the peer; the JSON handling of `config.c`; the
hand-over between the places thread and the main loop, TLS verification, and that the position
leaves the app only rounded to two decimals; no `innerHTML` in the editor; the hold logic of
switches and footer buttons (no way found to act without a completed hold, twice, or for another
entity); every handler returns early while the display is off; nothing in the widgets grows over
time.

Not covered: the sources of LVGL, cJSON, musl, libcurl, the Supervisor and Home Assistant;
statements about them in the findings are from memory unless the finding says otherwise. The
readers are models of the same family as the builders: T-0078 stays open.

## Functional test

_None._

## Log

- 2027-01-01 planner-fable: written on the maintainer's wish.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 planner-fable: ready -> in_progress
- 2027-01-01 planner-fable: in_progress -> review
- 2027-01-01 wolkstein: review -> done

## Review

By the maintainer on 2027-01-01, since the planner led the read: he went through the ticket and
found a ticket for each of the six findings of the table (T-0085 to T-0090, the last one still a
draft). He did not read the code. The look from outside that this read does not replace stays
open in T-0078.

## Result

Six findings with a ticket each: T-0085 to T-0089 are built, reviewed and released with 0.7.6;
T-0090 is a draft. 25 doubts and points of hardening are in T-0091. What was found sound is listed
under Verification.
