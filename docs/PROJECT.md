# Project: goals, rules, state

Read this first. It is kept short on purpose: every planner and every build agent reads it
before anything else. Keep it under 150 lines; details belong in
[architecture.md](development/architecture.md), [decisions.md](development/decisions.md) and
the tickets.

## What this is

A lightweight display for Home Assistant OS: an app (add-on) that draws a touch panel directly
on a display through Linux DRM/KMS, without X11, Wayland or a browser. It was written for a
Raspberry Pi 5 with 1 GB RAM and a Raspberry Pi Touch Display 2 (720×1280, portrait) in a camper
van, where a browser kiosk had failed for lack of memory.

## Rules, in order of priority

When two of them pull in different directions, the earlier one wins.

1. **Simplicity and low memory use.** The panel runs in about 10 MB RSS; every feature has to
   justify what it adds. Prefer a few lines of our own code to a dependency, a fixed-size
   table to a framework, and no feature to a half-needed one. New dependencies need a reason
   written into the ticket. `tools/check.py` holds program size and memory use against the limits
   in `tools/check/budgets.json`; raising one is a decision of the planner, with the reason in the
   ticket (see [workflow.md](development/workflow.md)).
2. **Robustness and little CPU time.** The panel runs for weeks unattended, on battery power.
   Nothing may block the main loop; no polling where Home Assistant can push; nothing is drawn
   while the display is off; failures of the network or of Home Assistant are normal states,
   not errors.
3. **Home Assistant security rating.** The app currently scores 7 of 8. No change may lower it:
   no extra privileges, no host network, no broader device access, ingress only for the editor.

Further rules that follow from what the app is for:

- **Privacy.** The app does not send anything to the internet on its own. The one exception is
  the `places` widget, which only works when the user adds it, sends the position rounded to
  about a kilometre, and is documented in `DOCS.md`. Anything new that leaves the device needs
  the same: opt-in, minimal data, documented.
- **The panel shows the truth.** A widget shows the state Home Assistant reports, never an
  assumption. No own calculations where Home Assistant already has a helper for it.
- **Usable with a finger, readable at a glance**, in a vehicle: large targets, no hidden
  gestures, destructive actions need a long press.

## State (version 0.7.7, 1 January 2027)

Working and confirmed on the device: DRM output and touch, connection to Home Assistant with
live entity updates, weather with forecast, gauge, bar, value, switch and push buttons, footer
button grid, energy widget fed by the energy dashboard, display off when idle (6 W to 3 W),
layout editor in the sidebar with entity suggestions, trip meter with price, places widget.

Built, not yet confirmed on the device: `aferiy_p280`, the first widget made for one device
(`src/integrations/`, D-027); hold time for switches and footer buttons.

Open, see `tools/tickets.py list`:

- Restarts without a closing log line are explained (T-0015): the host's out-of-memory killer ends
  the app and at times the Supervisor; what can be done outside the app is in T-0080.
- `python3 tools/check.py` builds the app and checks what can be checked without the device.
- Several things were only verified locally, not on the device; `python3 tools/tickets.py list --tests` shows which.

## How the work is organised

Every task is a ticket in `tickets/`, sized so that one agent can build it with the files the
ticket names. Sessions start with a plan and end with a review. The rules are in
[workflow.md](development/workflow.md); they apply to people and to AI agents alike.

## What is deliberately not here

No general dashboard engine, no theming system, no plugin interface, no cloud account, no
ratings or advertising in the places list. Requests in these directions are discussed against
rule 1 before a ticket is written.
