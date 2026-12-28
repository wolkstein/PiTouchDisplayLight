# Architecture

A map of the code, for planners who choose the `context:` of a ticket and for builders who need
to find their way. Update it in the same commit that changes what it describes.

## Layout of the repository

| Path | What it is |
|---|---|
| `repository.yaml` | Makes the repository installable as a Home Assistant app repository |
| `pi_touch_display_light/config.yaml` | App manifest: version, devices, options and their schema, ingress |
| `pi_touch_display_light/Dockerfile` | Two-stage Alpine build; fetches LVGL and the icon font |
| `pi_touch_display_light/CMakeLists.txt` | Build of the one executable |
| `pi_touch_display_light/src/` | The program, C11 |
| `pi_touch_display_light/web/editor.html` | The layout editor, one file, plain JavaScript |
| `pi_touch_display_light/DOCS.md`, `CHANGELOG.md` | Shown by Home Assistant to users |
| `.github/workflows/image.yaml` | Builds and publishes the image on pushes that touch the app |
| `.github/workflows/tickets.yaml` | Runs `tools/tickets.py check` |
| `tools/mock_ha.py`, `tools/test_app.py` | Mock Home Assistant and the test that runs the app against it, see [building.md](building.md) |
| `tools/check.py`, `tools/check/` | The one check command, its layouts and test container, see [building.md](building.md) |
| `.github/workflows/check.yaml` | Runs `tools/check.py` on changes to the app or the tools |
| `tools/tickets.py`, `tickets/` | Tickets and sessions, see [workflow.md](workflow.md) |
| `docs/PROJECT.md` | Goals, rules and state; read first |
| `docs/development/` | This file, [workflow.md](workflow.md), [builder.md](builder.md), [reviewer.md](reviewer.md), [building.md](building.md) (build, render, check, debug) and [decisions.md](decisions.md) (what was decided and why) |
| `tools/claude/` | Templates for a local `.claude/` (agents, skills, session-start hook); installed with `tools/tickets.py claude-setup` |

## The program

One process, one main loop, cooperative: everything is polled from `main.c`, nothing blocks.
Two helper threads exist, each for one blocking job, and both hand their result to the main
loop through a mutex-protected struct: connecting to Home Assistant (`ha.c`) and HTTP requests
for the places widget (`places.c`). Only the main loop touches LVGL and the entity table.

| File | Lines | Responsibility |
|---|---|---|
| `ptdl.h` | 200 | All shared types and prototypes. Start here. |
| `main.c` | 350 | Start-up, logging, signal handling, DRM and touch set-up, display power (DPMS), main loop, panel reload, `--snapshot` mode with its test aids `--press` and `--states` |
| `config.c` | 300 | App options, panel layout (from `/data/panel.json` or the options), colours, zones, trip meter state in `/data/trips.json` |
| `ha.c` | 565 | Home Assistant WebSocket API: auth, entity subscription, forecasts, energy statistics, service calls, entity list for the editor, demo data |
| `ws.c` | 185 | Minimal WebSocket client (RFC 6455, plain TCP) |
| `web.c` | 145 | Minimal HTTP server for the editor (ingress, port 8099) |
| `ui.c` | 1350 | The panel: fonts, tabs, every widget, footer. The largest file; see below. |
| `places.c` | 545 | Places from OpenStreetMap (Overpass) and Wikipedia introductions, via libcurl |
| `test.c` | 160 | The hardware test screen |
| `png_out.c` | 75 | PNG writer for snapshots |
| `lv_conf.h` | 45 | LVGL configuration |

### `ui.c` by section

The file is divided by comment banners `/* ---------- name ---------- */`: fonts, helpers,
weather, numbers (gauge, bar, value), switch, trip meter, places, energy, common. A ticket that
touches one widget usually needs `ptdl.h`, the widget's section and the section "common"
(`widget_build`, `widget_update`, `ptdl_ui_create`). When a ticket names `ui.c` as context, say
which sections matter.

Every widget has a `*_build` function that creates its LVGL objects once and a `*_update`
function that is called when its entity changes. Per-widget objects live in `wui_t`.

### Data flow

1. `config.c` reads the layout into `ptdl_info` (tabs, widgets, footer).
2. `ha.c` subscribes to every entity a widget names and keeps their states in a fixed table.
3. On a change `ha.c` calls `ptdl_ui_entity_changed`, which updates the widgets of that entity.
4. A tap calls `ptdl_ha_activate`, which only sends the service call; the widget changes when
   Home Assistant reports the new state.
5. Saving in the editor writes `/data/panel.json` and sets `ptdl_reload_requested`; the main
   loop destroys the UI, reloads the layout, resubscribes and builds the UI again.

### Things that are easy to get wrong

- The LVGL DRM driver installs its own tick based on host uptime. Use `ptdl_uptime_ms()` for
  our own timing.
- While the display is off, invalidation is disabled (`lv_display_enable_invalidation`). Every
  click handler returns early when `ptdl_screen_off` is set.
- `ptdl_ui_destroy` frees every `wui_t`; a widget that owns timers must delete them there.
- Unsigned time differences: read the clock after the poll, not before.
- A version bump touches three places: `config.yaml`, `PTDL_VERSION` in `ptdl.h`, and
  `CHANGELOG.md`. The image workflow tags the image with the version from `config.yaml`.

## Limits

Fixed sizes are in `ptdl.h`: 8 tabs, 48 widgets, 24 footer buttons, 64 entities, 8 zones,
7 place categories with 60 places each.

## External interfaces

- Home Assistant: `ws://supervisor/core/websocket` with `SUPERVISOR_TOKEN`.
- Ingress: HTTP on port 8099, only from 172.30.32.2.
- Internet, only for the places widget: Overpass servers and `*.wikipedia.org`.
- Files in `/data`: `options.json` (written by the Supervisor), `panel.json`, `trips.json`.
