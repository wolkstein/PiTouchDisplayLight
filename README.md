# Pi Touch Display Light

A Home Assistant app (formerly add-on) for Home Assistant OS that draws a touch panel straight onto
the display attached to the Home Assistant host: [LVGL](https://lvgl.io) on DRM/KMS, touch through
evdev. No X11, no Wayland, no browser. It is meant for hosts with little RAM, such as a Raspberry
Pi 5 with 1 GB and the Raspberry Pi Touch Display 2.

## Status

Version 0.1.0 is a hardware test only: colour bars, touch coordinates, four corners to tap and the
memory use of the app itself. The actual panel UI and the Home Assistant connection come next.

## Installation

1. In Home Assistant, go to Settings > Apps > Install app and add this repository:
   `https://github.com/wolkstein/PiTouchDisplayLight`
2. Install and start "Pi Touch Display Light". Home Assistant pulls the prebuilt image
   `ghcr.io/wolkstein/pi-touch-display-light`.
3. The app log shows which display and which touch device were found.

Other apps that use the same display (an X11 kiosk, for example) must be stopped.

## Options

| Option | Meaning |
|---|---|
| `drm_device` | DRM card, e.g. `/dev/dri/card1`. Empty = first card with a connected display. |
| `touch_device` | Input device, e.g. `/dev/input/event4`. Empty = first touch device. |

## Development

```sh
cd pi_touch_display_light
docker build -t pi-touch-display-light:dev .
docker run --rm -v "$PWD:/out" pi-touch-display-light:dev pi-touch-display-light --snapshot /out/snapshot.png
```

`--snapshot` renders the UI into a PNG without any hardware (720x1280 by default).
