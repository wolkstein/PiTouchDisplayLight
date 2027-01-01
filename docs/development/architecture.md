# Architecture

A map of the code, for planners who choose the `context:` of a ticket and for builders who need
to find their way. Update it in the same commit that changes what it describes. A file near its
limit of lines (`tools/check/budgets.json`) is a reason for a ticket that splits it.

## Layout of the repository

| Path | What it is |
|---|---|
| `repository.yaml` | Makes the repository installable as a Home Assistant app repository |
| `pi_touch_display_light/config.yaml` | App manifest: version, devices, options and their schema, ingress |
| `pi_touch_display_light/Dockerfile` | Two-stage Alpine build; fetches LVGL and the icon font |
| `pi_touch_display_light/CMakeLists.txt` | Build of the one executable |
| `pi_touch_display_light/src/` | The program, C11 |
| `pi_touch_display_light/web/editor.html` | The layout editor, one file, plain JavaScript |
| `pi_touch_display_light/README.md`, `DOCS.md`, `CHANGELOG.md`, `icon.png`, `logo.png` | Shown by Home Assistant to users; not in the image |
| `tools/draw_icon.py`, `tools/draw_icon_name.png` | Writes `icon.png` and `logo.png`; the second file is the name in the logo, set once, see the script |
| `.github/ISSUE_TEMPLATE/`, `.github/pull_request_template.md` | What GitHub puts into a new issue (`fault.md`, `idea.md`) or pull request; each repeats the rule on private data |
| `.github/workflows/image.yaml` | Builds and publishes the image on pushes that touch the app |
| `.github/workflows/tickets.yaml` | Runs `tools/tickets.py check` |
| `.github/workflows/tests.yaml` | Writes the open functional tests into a GitHub issue with `tools/tickets.py testplan --github` (GitHub part: `tools/tickets_github.py`) |
| `.github/workflows/codeql.yaml` | CodeQL on the C code, the editor's script and `tools/`, see [building.md](building.md) |
| `tools/mock_ha.py`, `tools/test_app.py` | Mock Home Assistant and the test that runs the app against it, see [building.md](building.md) |
| `tools/check.py`, `tools/check/` | The one check command, its layouts and test container, `editor.js`, which types into the editor without a browser, and `sanitize/`, the build with AddressSanitizer and UndefinedBehaviorSanitizer of `check.py sanitize`, see [building.md](building.md) |
| `tools/fuzz.py`, `tools/check/fuzz/` | Random input for the parsers (`check.py fuzz`): one target for each of `ws.c`, `ha.c`, `config.c`, `web.c` and `places.c` (the last with `places_fetch.c`), which includes that file with stand-ins for what is around it, and its seeds, see [building.md](building.md) |
| `tools/test_touch.py`, `tools/check/touch/` | The scripted finger: the test that runs the cases (`cases.json`) on small panels (`switches.json`, `trip.json`, `places.json`), and the test build with `finger.c`, see below |
| `.github/workflows/check.yaml` | Runs `tools/check.py`, and beside it `tools/check.py sanitize`, on changes to the app, the tools, `PROJECT.md` or this file |
| `.github/workflows/fuzz.yaml` | Runs `tools/check.py fuzz`: short on a push that touches the app's sources, long once a week |
| `tools/tickets.py`, `tickets/` | Tickets and sessions, see [workflow.md](workflow.md) |
| `docs/PROJECT.md` | Goals, rules and state; read first |
| `docs/development/` | This file, [workflow.md](workflow.md), [builder.md](builder.md), [reviewer.md](reviewer.md), [first-session.md](first-session.md) (the first Claude Code session), [building.md](building.md) (build, render, check, debug) and [decisions.md](decisions.md) (what was decided and why) |
| `tools/claude/` | Templates for a local `.claude/` (agents, skills, session-start hook); installed with `tools/tickets.py claude-setup` |

## The program

One process, one main loop, cooperative: everything is polled from `main.c`, nothing blocks.
Two helper threads exist, each for one blocking job, and both hand their result to the main
loop through a mutex-protected struct: connecting to Home Assistant (`ha.c`) and HTTP requests
for the places widget (`places.c`, whose thread makes the requests with `places_fetch.c`). Only the main loop touches LVGL and the entity table.

| File | Lines | Responsibility |
|---|---|---|
| `ptdl.h` | 226 | All shared types and prototypes. Start here. |
| `main.c` | 500 | Start-up, logging, the record of runs, signal handling, DRM and touch set-up, display power (DPMS), main loop, panel reload, `--snapshot` mode with its test aids `--press` and `--states` |
| `config.c` | 363 | App options, panel layout (from `/data/panel.json` or the options), the table of languages and `ptdl_tr`, colours, zones, trip meter state in `/data/trips.json` |
| `ha.c` | 600 | Home Assistant WebSocket API: auth, entity subscription, forecasts, energy statistics, service calls, entity list for the editor, demo data |
| `ws.c` | 185 | Minimal WebSocket client (RFC 6455, plain TCP) |
| `web.c` | 145 | Minimal HTTP server for the editor (ingress, port 8099) |
| `ui.c` | 323 | The panel: fonts, shared helpers, tabs, footer, clock, and the common part that calls the widgets through the table `defs` |
| `ui_common.h` | 54 | What the `ui*.c` files share: `wui_t` (the card of a widget), `wdef_t` (the record that describes a widget type), colours, sizes, fonts, helper prototypes. Private to them |
| `ui_<name>.c`, `ui_<name>.h` | 25 to 400 | One module per widget; see below |
| `ui_text.h`, `ui_<name>_text.h` | 17 to 68 | Dictionaries: the texts of the common part and of a widget in every language |
| `integrations/<name>/` | 228 | Widgets for one device, see below |
| `places.c` | 338 | Places: the lists of the categories and the article, the worker thread and what it hands to the main loop, the requests that wait, the geometry, the demo data |
| `places_fetch.c`, `places_fetch.h` | 392, 38 | The requests to OpenStreetMap (Overpass, the built-in servers are named here) and Wikipedia via libcurl, and the reading of the answers. The header is private to the two files |
| `places_text.h` | 99 | The dictionary of `places_fetch.c`: the kinds of places and what a place offers. The kinds are numbered as in `ptdl_place_t.kind` |
| `test.c` | 160 | The hardware test screen |
| `png_out.c` | 75 | PNG writer for snapshots |
| `lv_conf.h` | 45 | LVGL configuration |

### Test code

The release holds no code that only a test needs, except the small aids of the snapshot mode. The scripted finger
(`tools/check/touch/finger.c`) lies outside `src/` and is compiled in only when CMake gets its path in
`PTDL_FINGER`, which the Dockerfile beside it does. In the app that leaves one call in `run_snapshot` of `main.c` and a
prototype in `ptdl.h`, both under `#ifdef PTDL_FINGER`. The finger is an LVGL pointer device of its own; its
`off` and `on` repeat what `screen_power` in `main.c` does apart from the DRM call, so a change there has to be
made in both.

### The widgets

Every widget is a module `ui_<name>.c` with a small header `ui_<name>.h`. The header declares only
the module's record, a `wdef_t` such as `gauge_def`; everything else in the module is `static`, except
what `ptdl.h` declares for the rest of the app (`ptdl_ui_energy_changed`, `ptdl_ui_places_changed`,
`ptdl_ui_places_wiki_changed`, `ptdl_ui_places_seen`,
`ptdl_ui_places_article_shown`).

| Module | Lines | Widget types |
|---|---|---|
| `ui_weather` | 248 | `weather` and `weather_compact`: one condition table, one update function, two records |
| `ui_gauge` | 90 | `gauge` |
| `ui_bar` | 55 | `bar` |
| `ui_value` | 25 | `value` |
| `ui_number` | 30 | No widget: the number with its unit and the place in the range. Included only by gauge, bar and value |
| `ui_switch` | 225 | `switch`, and every footer button; the hold time of both |
| `ui_trip` | 216 | `trip` |
| `ui_places` | 396 | `places`: what is on screen. The data comes from `places.c` |
| `ui_energy` | 130 | `energy` |

- The record holds the size of the widget's state and its functions: `build` creates the LVGL objects
  once, `update` runs when the entity changes, `tick` once a second from the clock timer of `ui.c`,
  `destroy` before the state is freed. `tick` and `destroy` may be `NULL`.
- Two more members, also `NULL` for most: `entity` names the entities a widget reads besides `w->entity`,
  one per call, and `demo` gives a widget's entities their demo states. `ha.c` reaches them through
  `ptdl_ui_widget_entity` and `ptdl_ui_widget_demo`. `entity` is called before the widget is built, so it
  works from the layout (`w->entity`) alone. When one of these entities changes, `update` runs with the
  widget's own entity as the argument, as for `location`; it fetches the others with `ptdl_entity_get`.
- `ui.c` finds the record in the table `defs`, indexed by the widget type. Apart from `ptdl_ui_press`, a
  test aid for switches, nothing else in `ui.c` names a type.
- Each module defines the struct of its own state in its `.c` file, with `wui_t` as the first member.
  `ui.c` allocates it, creates the card and stores it in `w->ui`; it sees nothing of it but the card.
- What must survive a reload of the layout does not belong into that state. Places keeps the chosen
  category and radius in file-level statics for this reason.
- A widget module never includes the header of another widget. What two of them need becomes a
  helper in `ui.c`, declared in `ui_common.h`.
- A text a widget shows that does not come from the configuration or from Home Assistant stands in
  its dictionary, `ui_<name>_text.h` beside it, which only that widget includes: an enum of the ids and
  a `static const ptdl_text_t <name>_text[]` with designated indexes, one row per text, the languages in
  the order of the enum in `ptdl.h`. `ptdl_tr` gives the text in the current language, and the English
  one where the row has none. The texts of the common part (weekdays, months, date, state of the
  connection) are in `ui_text.h`, included only by `ui.c`; a widget reaches the date through `weekday`
  and `fmt_date`. A row may be a `printf` format: then every language takes the same arguments in the
  same order and of the same types, and a comment at the row says so. The compiler cannot check such a
  format, so keep these rows few, and use two texts where a language needs another order of words.
  Directly above the table stands one comment line that says which column is which language. Words that
  are the same in all languages today, units such as "min" included, are rows too. The log stays English
  (D-028). `ui_trip_text.h` is the model. `places_fetch.c`, which makes texts for the places widget but
  is not a widget, has its dictionary in `places_text.h`.
- A ticket for one widget usually needs `ptdl.h`, `ui_common.h` and the two files of the widget.

To add a widget:

1. `ui_<name>.c` with the state and the functions, and `ui_<name>.h` with the record. What the widget
   owns besides LVGL objects (a timer) is released in its `destroy`.
   With it `ui_<name>_text.h`, its dictionary, with every text it shows that does not come from the
   configuration; English is always filled in and is what a language without an entry shows.
2. `ui.c`: include the header, one line in the table `defs`.
3. The file in `CMakeLists.txt`, the type in `ptdl.h` and in `types[]` of `config.c` (same order).
4. The editor (`web/editor.html`), `DOCS.md`, the list of types in the schema of `config.yaml`, and a
   layout in `tools/check/layouts/`.

### To add a language

Further languages are welcome.

1. `ptdl.h`: one entry in the enum, before `PTDL_LANG_N`.
2. `config.c`: one entry in the table `langs`: its code, and whether it writes a decimal comma. The
   build fails when it is missing.
3. The code in the schema of `language` in `config.yaml`, and in the editor (`web/editor.html`), which
   has dictionaries of its own.
4. The texts, widget by widget: one more column in a `*_text.h`. A language may be given for one widget
   only, or for some of its rows; what is missing shows in English. In every header that gets the new column,
   extend the comment line above the table that names the columns. Nobody has to translate all widgets
   at once. A row that is a `printf` format keeps the arguments its comment names.

### Integration widgets

Widgets for one device live in `src/integrations/<name>/`, apart from the standard widgets (D-027). The
rules are in `src/integrations/README.md`. They use the same record and the same helpers.

| Folder | Lines | Widget type |
|---|---|---|
| `aferiy_p280` | 229 | `aferiy_p280` (`ui_aferiy_p280`): a power bank connected through ESPHome. Reads twelve entities |

To add one, follow the steps above with these differences:

1. The files, the dictionary included, go into `src/integrations/<name>/`, with a `REQUIREMENTS.md` as the README there asks.
   Fill in `entity` when the widget reads more than one entity, and `demo` so that the pictures show
   something. No branch for the type in `ha.c`.
2. In the editor, one entry in `INTEGRATIONS` instead of `types` and `FIELDS`.
3. In `DOCS.md`, a part of "Widgets for one device".
4. A check layout of its own: a tab added to an existing layout changes every picture of it.

### Data flow

1. `config.c` reads the layout into `ptdl_info` (tabs, widgets, footer).
2. `ha.c` subscribes to every entity a widget names, in the layout or through `entity` of its record, and keeps their states in a fixed table.
3. On a change `ha.c` calls `ptdl_ui_entity_changed`, which updates the widgets of that entity.
4. A tap calls `ptdl_ha_activate`, which only sends the service call; the widget changes when
   Home Assistant reports the new state. A button with a hold time (`w->hold_ms`) does the same when
   the hold is complete.
5. Saving in the editor writes `/data/panel.json` and sets `ptdl_reload_requested`; the main
   loop destroys the UI, reloads the layout, resubscribes and builds the UI again.

### Things that are easy to get wrong

- The LVGL DRM driver installs its own tick based on host uptime. Use `ptdl_uptime_ms()` for
  our own timing.
- While the display is off, invalidation is disabled (`lv_display_enable_invalidation`). Every
  click handler returns early when `ptdl_screen_off` is set.
- `ptdl_ui_destroy` frees the state of every widget; a widget that owns timers must delete them in the
  `destroy` of its record, which is called just before.
- A hold (`ui_switch.c`) is counted from `LV_EVENT_PRESSING`, which LVGL sends with every reading of the
  touch, not by a timer or an animation: those could fire after the finger has gone while the main loop
  was busy, and would have to be released. LVGL tells a button nothing when a scroll starts on it; it
  shows in `lv_indev_get_scroll_obj`. With the flag `PRESS_LOCK`, the default, a finger that slides off
  a button still counts as on it, and lifting it there is a click. `tools/test_touch.py` checks all of this;
  a change to what a touch does changes its cases with it.
- A hold ends with any change of the entity's state string, not only of `on`: a cover is `open` or `closed`.
  While any button of an entity waits for an answer (`pending`), no button with a hold time takes a new hold
  for that entity, and a mere change of attributes does not end the wait of such a button: a second toggle
  would undo the first.
- What the user typed into a number field that the browser cannot parse reaches the editor's script as an
  empty value. Where losing it matters, use a text field and check it, as `hold` does (`holdTime`).
- Unsigned time differences: read the clock after the poll, not before.
- `ptdl_uptime_ms()` starts again at 0 after 49.7 days, and the panel is meant to run longer. Keep the time
  of the last event and compare `now - then` with a duration; never keep a time in the future and compare
  `now` with it. To show how long the app has run, use `ptdl_uptime_s()`.
- Places keeps one list per category, the last one that came, with the position it is for and the distance
  up to which it is complete (`full_km`); `places_check` answers a radius from it when it can. Starred sights
  and hospitals are kept first, so that distance is that of the nearest place left out, not of the farthest kept.
- All places widgets share these categories but may have different positions. Without a tap only the widget that
  is shown may change a category, and an error stays for its waiting time even when the list at hand would do:
  clearing it sooner also ends the wait, and the search that failed is sent again too often.
- The worker of `places.c` is told through flags in `wk`, under its mutex: `shown`, and `stop` for a request no
  category waits for any more. `places_fetch.c` does not see `wk`: it asks `places_shown()` and `places_stop()`,
  and returns what it found for `places.c` to write into `wk`. `stop` is read in libcurl's transfer callback,
  which comes once a second when no data moves. What is asked for next is never stored: it is the category that is still loading.
- A version bump touches four places: `config.yaml`, `PTDL_VERSION` in `ptdl.h`, `CHANGELOG.md`
  and the "State" heading of [PROJECT.md](../PROJECT.md); the `rules` step of `tools/check.py`
  fails when they disagree. The image workflow tags the image with the version from `config.yaml`.

## Limits

Fixed sizes are in `ptdl.h`: 8 tabs, 48 widgets, 24 footer buttons, 64 entities, 8 zones,
7 place categories with 60 places each. An `aferiy_p280` widget uses 12 of the entities. An entity beyond
the limit is left out and named in the log.

## External interfaces

- Home Assistant: `ws://supervisor/core/websocket` with `SUPERVISOR_TOKEN`.
- Ingress: HTTP on port 8099, only from 172.30.32.2.
- Internet, only for the places widget: Overpass servers and `*.wikipedia.org`.
- Files in `/data`: `options.json` (written by the Supervisor), `panel.json`, `trips.json`,
  `runs.log` (the last starts and stops, about 20 lines, written by `main.c`).
