
# Building and checking locally

Everything runs in Docker; nothing needs to be installed on the host. Commands are run from the
repository root. The local image is for the host's architecture and is only for testing; the
released arm64 image is built by GitHub Actions.

## Build

```
docker build -q -t pi-touch-display-light:dev pi_touch_display_light
```

The build uses `-Wall -Wextra`. Do not leave new warnings.

## Render the panel into a picture

The app can draw into a PNG instead of a display. Put an options file and the output in a
scratch directory outside the repository (`$S` below).

```
docker run --rm -e TZ=Europe/Berlin -v "$S:/out" pi-touch-display-light:dev \
  pi-touch-display-light --snapshot /out/panel.png --options /out/options.json --demo --tab 0
```

- `--options file.json`: a layout in the format of the app options (see `DOCS.md`).
- `--demo`: fills every entity with plausible demo values, no Home Assistant needed.
- `--tab N`: which tab to show. `--size WxH`: other resolution (default 720x1280).
- `--run SECONDS`: keep running that long before the picture is written; also serves the
  editor. With `-e PTDL_WEB_ANY=1 -e PTDL_WEB_PORT=18095 --network host` the editor API is
  reachable at `http://127.0.0.1:18095/`.

Look at the picture. A render that nobody looked at is not a verification.

## Environment variables for development

| Variable | Effect |
|---|---|
| `PTDL_PANEL_FILE`, `PTDL_TRIP_FILE` | Where the editor layout and the trip meter state are stored (default `/data/...`) |
| `PTDL_FONT_DIR` | Where the fonts are |
| `PTDL_HA_HOST`, `PTDL_HA_PORT`, `SUPERVISOR_TOKEN` | Connect to a mock Home Assistant instead of the Supervisor |
| `PTDL_WEB_PORT`, `PTDL_WEB_ANY` | Editor port; accept any peer instead of only ingress |
| `PTDL_TEST_POSITION=lat,lon` | Position for the places widget instead of the entity |
| `PTDL_TEST_CATEGORY=N` | Places category shown at start (0 to 6) |
| `PTDL_DEMO_DETAIL=1` | Places: open the details of the first place |

Tests of the places widget against the real services use a neutral position, never a real
one: `PTDL_TEST_POSITION=49.41,8.69`. Keep such tests few; the servers are run by volunteers.

## Checks before a commit

```
python3 tools/tickets.py check
```

YAML files parse:

```
docker run --rm -v "$PWD:/w" alpine:3.22 sh -c 'apk add -q yq && for f in /w/repository.yaml /w/pi_touch_display_light/config.yaml /w/.github/workflows/*.yaml; do yq e . "$f" >/dev/null && echo "ok $f"; done'
```

The editor's script is valid JavaScript (extract the `<script>` block of `web/editor.html` to
`$S/editor.js` first):

```
docker run --rm -v "$S:/w" node:22-alpine node --check /w/editor.js
```

## Debugging

- The log is the app's stdout. Every start, stop, connection change and failure writes a line;
  the heartbeat `Alive: uptime ..., RSS ..., loops` appears once a minute. When a fault leaves
  no line, adding the line is the first fix.
- Lifetime errors (widgets, timers, panel reload): build the debug variant inside the build
  stage of the Dockerfile and run it under valgrind with `--snapshot ... --demo --run 40`
  while saving layouts through the editor API.
- Connection behaviour: point the app at a mock server with `PTDL_HA_HOST` and `PTDL_HA_PORT`.
  The mock server is not in the repository yet (T-0017).

## What cannot be checked here

Real DRM output, touch, display power, the Supervisor, ingress inside Home Assistant, memory
use on the device. Name these in the ticket's Verification section as checks for the
maintainer.
