# Decisions

What was decided, why, and what would have to change for the decision to be looked at again.
A ticket that changes one of these says so in its Context and updates the entry in the same
commit; a new decision of this weight gets the next number. Entries are never deleted: a
decision that no longer holds is marked as replaced, with the number of its successor.

The three rules these decisions keep referring to are in [PROJECT.md](../PROJECT.md):
(1) simplicity and low memory, (2) robustness and little CPU time, (3) security rating.

## Platform

**D-001 Draw directly through DRM/KMS, no browser, no X11 or Wayland.**
Why: a browser kiosk did not run acceptably on a Raspberry Pi 5 with 1 GB RAM next to Home
Assistant; the native panel needs about 10 MB. Revisit: never for the default path; this is
what the project is.

**D-002 C11 with LVGL, built into one executable.**
Why: LVGL brings DRM output, evdev input, widgets and TrueType rendering in one small library
without a runtime. Revisit: if LVGL drops the Linux DRM driver.

**D-003 Text with DejaVu Sans, symbols with Material Design Icons, rendered by TinyTTF from
memory-mapped font files.**
Why: German and other European text needs more than LVGL's built-in ASCII fonts; the icon font
matches the icon names Home Assistant uses; mapping the files keeps them out of the heap.
Revisit: if a language needs glyphs DejaVu lacks.

**D-004 The LVGL version is pinned by tag in the Dockerfile and in CMake.**
Why: the display power code reads the beginning of the DRM driver's private data
(`int fd; uint32_t conn_id`), which a new LVGL version may change. Revisit: on every LVGL
update, check that struct before anything else.

## Talking to Home Assistant

**D-005 Connect through the Supervisor proxy (`ws://supervisor/core/websocket`) with
`SUPERVISOR_TOKEN`.**
Why: no token to configure, no network exposure, `homeassistant_api: true` is all the app
asks for (rule 3). Revisit: only if the app should also run outside Home Assistant OS.

**D-006 Our own minimal WebSocket client and HTTP server instead of libraries.**
Why: plain TCP inside the Supervisor network, a handful of message types; a library would be
larger than the code it replaces (rule 1). Revisit: if TLS or HTTP features beyond GET and
POST of small bodies are needed on these two paths.

**D-007 The panel never assumes a state.**
A tap sends the service call and nothing else; the widget changes when Home Assistant reports
the new state. While waiting, a button shows that it waits. Why: the panel switches real loads
in a vehicle; a wrong display is worse than a slow one. Revisit: no.

**D-008 No maths of our own where Home Assistant already has it.**
Energy comes from the energy dashboard's statistics; the trip meter counts the gain of an
existing total. Why: one source of truth, no second set of numbers that disagrees with Home
Assistant, less code (rule 1). Revisit: per case, if Home Assistant cannot provide a value.

**D-009 Subscribe, do not poll.**
Entities arrive through `subscribe_entities`; only the energy statistics are fetched on a
timer (five minutes), because Home Assistant writes them at that pace. Why: rule 2.

## Configuration

**D-010 The layout lives in `/data/panel.json`, written by our own editor; the app options are
only the starting point.**
Why: the schema of app options has no entity selector, and editing a layout as YAML on a phone
was a real obstacle. Revisit: if Home Assistant offers entity selectors for app options.

**D-011 The editor is one static HTML file with plain JavaScript, served through ingress.**
Why: no build step, no framework, nothing to keep up to date; ingress gives authentication and
keeps the security rating (rule 3). The server accepts only the ingress peer.

**D-012 Saving a layout rebuilds the panel inside the running process.**
Why: a restart would blank the display and reconnect; rebuilding takes a moment. The price is
that every widget must release what it owns besides LVGL objects (a timer) in the `destroy`
function of its record, which `ptdl_ui_destroy` calls.

## Running unattended

**D-013 The display is switched off by DPMS when idle, and nothing is drawn while it is off.**
Why: measured 6 W on, 3 W off, on a battery-powered system. The touch stays on to wake it, and
the waking touch must never operate anything.

**D-014 Threads only for jobs that block, one job each, results handed to the main loop.**
Connecting to Home Assistant and HTTP requests of the places widget. Only the main loop
touches LVGL and the entity table. Why: a blocked main loop looks like a dead panel and once
did; more threads would mean locking around LVGL (rules 1 and 2).

**D-015 The log explains itself.**
Start, stop, every connection change and every failure write a line with the reason; a
heartbeat shows uptime and memory once a minute. Why: the log is the only window into a panel
in a vehicle, and Home Assistant's log view loses lines around restarts.

## Privacy and the internet

**D-016 The app does not contact the internet on its own. The places widget is the one
exception, and only when the user adds it.**
Why: the position of a camper is the position of its owners. Revisit: anything new that leaves
the device needs the same three things: opt-in, minimal data, documented in `DOCS.md`.

**D-017 The position sent to the map server is rounded to about one kilometre; distances are
computed on the device.**
Why: the server needs to know the area, not the parking spot.

**D-018 Places come from overpass.private.coffee and ovp.dresel.systems, not from
overpass-api.de.**
Why: the main Overpass instance discourages use as a backend for apps; these two allow it
(checked on 28 December 2026). They are run by volunteers: requests only while the widget is
visible, at most every ten minutes without a tap, with a fallback from one to the other.
Revisit: if their terms change; the option `places_server` lets a user point to another one.

**D-019 Wikipedia is asked only for the article a place names, never with a position.**
Why: its nearby search returns whatever has coordinates, not what is worth seeing, and would
receive the position. A sight that has an article is marked and listed first instead.

**D-020 Phone numbers for help are shown only when verified from an official source.**
112 always; the medical advice line only for Germany so far. Why: a wrong number in an
emergency is worse than none.

**D-021 libcurl is the accepted dependency for HTTPS.**
Why: TLS is not something to write ourselves. It is initialised only when the places widget
makes its first request. Revisit: if it turns out to cost more memory on the device than the places
widget is worth (not measured yet, see T-0014).

**D-026 The app does not turn a position into a place name; Home Assistant does.**
A weather widget shows the name that an entity of Home Assistant holds, and no name when none is
given. `DOCS.md` describes one way to fill such an entity from OpenStreetMap. Why: the app would
repeat what Home Assistant can do, and a widget that needs no internet would start to contact it
(D-016, rule 1). Two shortcuts were looked at and dropped: the weather entity carries no place
name, and the addresses in the answers of the places widget are those of the listed places, are
often missing, and exist only with that widget. Revisit: if Home Assistant offers the name of its
own location.

## Widgets for one device

**D-027 Widgets made for one device or integration are allowed, and live apart from the standard
widgets.**
They have a folder each in `src/integrations/`, with a `REQUIREMENTS.md` that states what they depend
on, and a group of their own in the editor and in `DOCS.md`. They do the arithmetic the integration
leaves to the user, which D-008 otherwise avoids. All of them are compiled into the one image. Why:
they are made to measure, carry assumptions of their own and depend on repositories outside this
project, so they must not blur what the standard widgets promise; in return they spare the user
collecting a dozen sensors with misleading names. One image serves all users, a widget costs
little (the first one and the structure for it: 12 KiB), and the size limit of `tools/check.py` guards that. Revisit: when that limit is reached.

## Languages

**D-028 The texts of the widgets come from a dictionary per widget, a header with a table.**
A language is a number (`PTDL_LANG_EN`, `PTDL_LANG_DE`), and one table in `config.c` holds what belongs
to a language as such: its code and whether it writes a decimal comma. An unknown code is English. A
text is one row with a column per language, and a language without an entry in a row shows the English
one. Each widget has its dictionary in `ui_<name>_text.h` beside it and uses no other; the common part
has `ui_text.h`. Names and units from the layout, states and place names from Home Assistant, and the
log, which stays English, are not part of it. Why: a further language is then a column and no change to
the code of a widget, and whoever writes a widget brings its languages without having to supply them for
all the others. A header per widget instead of one file for all keeps this independence with a table and
nothing else (rule 1); `gettext` or files read at run time would add a dependency and memory for a few
columns of text. Revisit: if a language needs plural forms or an order of words that two texts cannot
give.

## The project itself

**D-022 Releases are images built by GitHub Actions from `main`; pushing `main` publishes the
version in `config.yaml`.**
Why: Home Assistant pulls a prebuilt arm64 image, which a 1 GB device could not build itself.

**D-023 Everything in the repository is English; development with AI agents is welcome and
bound to tickets, review and evidence.**
See [workflow.md](workflow.md).

**D-025 The licence is the GNU General Public License, version 3 or any later version.**
Why: the project is for tinkerers rather than commercial vendors, and improvements should stay
open; whoever builds the panel into something of their own passes their changes on. Later
versions are accepted because the licence itself promises that they keep its spirit
(section 14). Everything linked or bundled is compatible with it. Revisit: only together with
all contributors, since each holds the rights to their own contribution.

**D-024 `.claude/` is not part of the repository.**
Why: it is each developer's own. The rules are in `CLAUDE.md` and `docs/`; agents, skills and a
hook are templates in `tools/claude/`.
