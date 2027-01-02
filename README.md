# Pi Touch Display Light

A Home Assistant app (formerly add-on) for Home Assistant OS that draws a touch panel straight onto
the display attached to the Home Assistant host: [LVGL](https://lvgl.io) on DRM/KMS, touch through
evdev. No X11, no Wayland, no browser. It is meant for hosts with little RAM, such as a Raspberry
Pi 5 with 1 GB and the Raspberry Pi Touch Display 2.

## Best Use Case: Campervans, RVs, Boats & Off-Grid Setups

This app was built for mobile and off-grid installations, where space, vibration and power consumption
matter most:

- **One compact unit.** The Raspberry Pi is screwed onto the back of the *Raspberry Pi Touch Display 2*,
  so computer and display are one part of little depth. It can be set flush into furniture or a wall,
  without brackets and without loose cables between the two.
- **One power consumer.** No tablet, no separate display with a microcontroller of its own, no second
  power supply: the Home Assistant server and its control panel are the same device on one supply.
- **No kiosk browser.** The app draws the panel itself and takes about 10 MB of RAM. A browser kiosk
  on the same Raspberry Pi with 1 GB had failed for lack of memory; that is why this app exists.
- **The display really goes off.** After an idle time you choose, the display is switched off, not
  dimmed: it saves battery power (on the maintainer's unit about 6 W become 3 W) and nothing lights
  the sleeping area at night. A touch brings it back and does nothing else.
- **Safe on the road.** A switch can ask for a hold of up to 5 seconds, with a bar that shows the
  progress, so that a bump in the road or a sleeve does not switch anything.

### Built into a panel

<p>
  <a href="docs/images/mount-assembled-front.png"><img src="docs/images/mount-assembled-front.png" width="220" alt="The display built into a panel, seen from the front: only the bezel and the screen show"></a>
  <a href="docs/images/mount-assembled-back.png"><img src="docs/images/mount-assembled-back.png" width="220" alt="The same from the back: the frame in the cutout, the display in it and the Raspberry Pi on the back of the display"></a>
</p>
<p>
  <a href="docs/images/mount-exploded-front.png"><img src="docs/images/mount-exploded-front.png" width="330" alt="The parts drawn apart, from the front: bezel, display, Raspberry Pi, frame and the panel with its cutout"></a>
  <a href="docs/images/mount-exploded-back.png"><img src="docs/images/mount-exploded-back.png" width="330" alt="The parts drawn apart, from the back"></a>
</p>

This is the maintainer's mount. A frame sits in a cutout of the panel and is screwed to it, the display
is screwed into the frame with the Raspberry Pi on its back, and a bezel covers the frame and the edge
of the cutout. Nothing else is needed: no tablet, no second computer, no browser.

The two parts are here as STEP files, to take as they are or to adapt:
[frame](docs/stepfiles/van-display-frame.step) and [bezel](docs/stepfiles/van-display-bezel.step).
For the cutout there is a [drilling and sawing template](docs/stepfiles/van-display-drilling-and-sawing-template.pdf)
to print at actual size; it carries two check lengths of 100 mm to measure before sawing.

| | |
|---|---|
| Cutout | 129.2 x 198.3 mm, corner radius 12.5 mm |
| Fastening | 4 wood screws of 3.5 mm, hole pattern 140.24 x 120 mm |
| Screw flange of the frame | 151.2 x 220.3 mm |
| Bezel, outside | 155.6 x 224.7 mm |

## Features

- Tabs with configurable widgets: weather with forecast, energy, gauge, bar, value, switch, resettable trip meter,
  places around the current position (sights, food, camping, supplies, culture; from OpenStreetMap)
- Widgets made for one device, kept apart from the general ones: so far the AFERIY P280 power bank through ESPHome
- Coloured zones for gauges and bars, e.g. red/yellow/green for a battery or a tank
- A footer grid of buttons that stays visible on every tab
- A hold time for switches and footer buttons: a button can wait for a hold of up to 5 seconds before it acts, with a bar that shows the progress, see [DOCS.md](pi_touch_display_light/DOCS.md#hold-time)
- A layout editor inside Home Assistant with entity suggestions; changes show up without a restart
- Live values through the Home Assistant WebSocket API, no polling
- About 10 MB of RAM

The layout is set up in the editor or in the app configuration, see [DOCS.md](pi_touch_display_light/DOCS.md).

The weather widgets can show the name of the place you are at. The app does not look it up itself;
[DOCS.md](pi_touch_display_light/DOCS.md) describes how Home Assistant gets it from OpenStreetMap.

## What it looks like

<p>
  <a href="docs/images/weather.png"><img src="docs/images/weather.png" width="180" alt="Weather tab with the current weather and the forecast"></a>
  <a href="docs/images/controls.png"><img src="docs/images/controls.png" width="180" alt="Controls tab with gauges, bars, switches and the trip meter"></a>
  <a href="docs/images/energy.png"><img src="docs/images/energy.png" width="180" alt="Energy tab"></a>
  <a href="docs/images/places.png"><img src="docs/images/places.png" width="180" alt="Places tab with a list of places around the current position"></a>
</p>
<p>
  <a href="docs/images/power-bank.png"><img src="docs/images/power-bank.png" width="360" alt="Widget for the AFERIY P280 power bank"></a>
</p>

The app draws these pictures itself, with invented demo data (`--snapshot --demo`). They are upright,
720x1280, because that is how the Raspberry Pi Touch Display 2 is built and the app draws to the
display as it is. A setting for the orientation does not exist yet.

## Status

In daily use on the maintainer's panel; what each version changed is in
[CHANGELOG.md](pi_touch_display_light/CHANGELOG.md). Tested on one Raspberry Pi 5 with the Raspberry Pi
Touch Display 2 under Home Assistant OS; nothing else has been tried yet.

## Installation

The app is built for 64-bit ARM (`aarch64`) only.

The display needed no setting up on the one device tried: a Raspberry Pi Touch Display 2 under Home
Assistant OS, connected to the display connector of the Raspberry Pi 5 that is nearer to the
micro-HDMI sockets (the other connector is untried). It showed the boot messages and then the console
of Home Assistant before the app was started.

1. Add this repository to Home Assistant with one click:

   [![Add the app repository to your Home Assistant](https://my.home-assistant.io/badges/supervisor_add_addon_repository.svg)](https://my.home-assistant.io/redirect/supervisor_add_addon_repository/?repository_url=https%3A%2F%2Fgithub.com%2Fwolkstein%2FPiTouchDisplayLight)

   Or by hand: go to Settings > Apps > Install app, open the menu, choose "Repositories", select
   "Add" and enter `https://github.com/wolkstein/PiTouchDisplayLight`.
2. Install and start "Pi Touch Display Light". Home Assistant pulls the prebuilt image
   `ghcr.io/wolkstein/pi-touch-display-light`.
3. The app log shows which display and which touch device were found.
4. The display now shows the time, the date and one weather widget for the entity
   `weather.forecast_home`. Change the layout in the editor: "Open web UI" on the app page, or
   "Touch Panel" in the sidebar if the app is shown there. See [DOCS.md](pi_touch_display_light/DOCS.md#editor).

Other apps that use the same display (an X11 kiosk, for example) must be stopped.

No picture, a picture but no touch, or the app found stopped? See
[When something does not work](pi_touch_display_light/DOCS.md#when-something-does-not-work).

## How this project is built

Every change is a ticket in [tickets/](tickets/). The maintainer and an AI planner write the tickets;
AI builders of three tiers (small, standard, complex) build them, one ticket each. Nothing is done
without a review by someone other than its builder, and a change that could switch a load gets an
independent review. `tools/check.py` runs on each push or pull request that touches the app or the
tools: it builds the app, renders the pictures, checks the size limits, runs a mock Home Assistant and
scripted touches, and checks the YAML files and the rules. What needs the real display is a functional
test by the maintainer; the open ones are listed in the issue
[Functional tests](https://github.com/wolkstein/PiTouchDisplayLight/issues?q=label%3Afunctional-tests),
and confirmed ones stay there, struck through. Roles and tiers: [docs/development/workflow.md](docs/development/workflow.md).
Start with [docs/PROJECT.md](docs/PROJECT.md) and [CONTRIBUTING.md](CONTRIBUTING.md).
Your first session with Claude Code: [docs/development/first-session.md](docs/development/first-session.md).

To try the app without hardware:

```sh
cd pi_touch_display_light
docker build -t pi-touch-display-light:dev .
docker run --rm -v "$PWD:/out" pi-touch-display-light:dev pi-touch-display-light --snapshot /out/snapshot.png --demo
```

`--snapshot` renders the UI into a PNG without any hardware (720x1280 by default). `--demo` fills the
widgets with invented values, `--options file.json` loads a configuration, `--tab N` selects a tab.

## Maintainer

Michael Wolkstein (aka Wolke), [@wolkstein](https://github.com/wolkstein). Questions, problems and ideas are welcome as issues in this repository; how to
contribute is described in [CONTRIBUTING.md](CONTRIBUTING.md).

## Licence

Pi Touch Display Light is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software Foundation, either
version 3 of the License, or (at your option) any later version. It is distributed in the hope
that it will be useful, but without any warranty. See [LICENSE](LICENSE).

The mount in `docs/stepfiles/` is the maintainer's own design and comes under the same licence. Its
pictures also show the Raspberry Pi and the display, drawn from the models Raspberry Pi publishes.

## Licences of bundled files

The image contains the fonts DejaVu Sans (Bitstream Vera licence) and Material Design Icons
(Apache License 2.0), and is built with LVGL (MIT).
