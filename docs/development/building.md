
# Building and checking locally

## What you need

- Docker on Linux: the app is built and run in containers, and the tests against the mock Home
  Assistant use the host network.
- Python 3.8 or newer, with the standard library only: no `pip install`.
- The network: building the image and checking the YAML files download what they need.
- On Windows, work inside WSL (a Linux inside Windows). macOS is untried.

For tickets and documents, Python alone is enough.

## Commands and images

Commands are run from the repository root. The local image is for the host's architecture and is
only for testing; the released arm64 image is built by GitHub Actions.

## Check everything

```
python3 tools/check.py
```

The one command for builders, reviewers and CI. One `PASS`, `WARN` or `FAIL` line per step, the
reason below a failed or warning one, exit code 0 only when none fails:

| Step | What it checks |
|---|---|
| build | The app image builds (and the test image in `tools/check/`, which adds libfaketime), and the app's own sources compile without a warning |
| render | Every widget type that `config.c` accepts is in a layout. Every tab of every layout in `tools/check/layouts/` and every case in `tools/check/cases.json` is drawn: the app exits cleanly and accepts the whole layout; the picture has the right size (720x1280 unless the case names another) and is not blank |
| budgets | The stripped executable, the files of the image and the peak memory of the renders (the largest of all pictures) stay within the limits in `tools/check/budgets.json`. Measured on the host's architecture, so it guards against growth and says nothing about the device. Who may raise a limit: [workflow.md](workflow.md) |
| mock test | `tools/test_app.py`, see below |
| touch | `tools/test_touch.py`: a scripted finger moves over the panel, and the service calls that arrive are the expected ones, see "Test what a touch does" below. All cases, about a minute. Not with `--quick` |
| YAML files | `*.yaml` in the root, in the app folder and among the workflows parse |
| editor script | The script in `web/editor.html` is valid JavaScript, and in a stand-in for the page (`tools/check/editor.js`, no browser) its hold time fields keep, mark and report what is typed as they should, the position entity of a places widget survives saving, a tab name is no longer than the app keeps, and a layout that cannot be loaded cannot be saved over |
| rules | The version is the same in `config.yaml`, `ptdl.h`, the first heading of `CHANGELOG.md` and the "State" heading of [PROJECT.md](../PROJECT.md); every `src/**/*.c` is named in [architecture.md](architecture.md), with or without `.c`. `WARN`, not a failure: a `.c`, `.h`, `.html` or `.py` file under `src/`, `web/` or `tools/` has more lines than its limit in `tools/check/budgets.json` (`lines`); split it, or raise the limit with a reason in the commit |
| tickets | `tools/tickets.py check` |

`--quick` does not build the app images if there are any: it then checks them as they are, not
your latest sources. It also leaves out the step `touch`. For what must be installed, see "What you
need"; the YAML step downloads `yq` each time. `.github/workflows/check.yaml` runs the command on
pushes and pull requests that touch the app, the tools, `docs/PROJECT.md` or `architecture.md`.

A new widget type goes into one of the layouts in the same commit; the render step fails until it
does. It reads the list of types from the `types[]` table in `config.c`.

The warnings are not read from the output of `docker build`, which says nothing about a step taken
from the cache. Instead the build stage of the Dockerfile is kept as the image
`pi-touch-display-light:build`, and the app's sources (not LVGL) are compiled in it once more.
Warnings located in `/lvgl/` do not count, also when compiling the app raises them.

### Cases: states a layout alone does not show

`tools/check/cases.json` is a list; each entry is drawn as a picture of its own:

| Key | Meaning |
|---|---|
| `name` | Name of the picture (required) |
| `layout` | Name of a file in `layouts/`, without `.json` (required) |
| `tab` | The one tab to draw, as `name.png`. Without it all tabs, as `name-tabN.png` |
| `size` | Screen size such as `800x480`, passed as `--size` |
| `env` | Environment variables for the app, see the table below |
| `trips` | Stored state of the trip meters, the content of `PTDL_TRIP_FILE` |

A case with a `tab` must differ from the picture of that tab of the plain layout, otherwise the
step fails: its setting had no effect. Times in `trips` are seconds since 1970; the fixed clock
stands at 1781519696.

Not covered: a switch waiting for Home Assistant. Without a connection the click handler returns
before it changes the button, so `--press` with `--demo` draws the same picture.

### Compare pictures before and after a change

```
python3 tools/check.py render "$S/before"
# change the code
python3 tools/check.py render "$S/after"
diff -r "$S/before" "$S/after" && echo "pictures unchanged"
```

The clock is fixed (to 15 June 2026, 12:34:56, Europe/Berlin), so the same code gives
byte-identical files. The pictures use demo data and no network. Keep them outside the
repository. `diff` says nothing about whether a picture is right: look at the ones that changed,
and at all of them when the layouts changed.

A green check does not replace looking at what you changed.

### The pictures in the README

`python3 tools/check.py pictures` renders as `render` does and writes the five pictures that
`README.md` shows into `docs/images/`, compressed. Run it after a change that alters one of these
views (the four tabs of the English layout, the card of the power bank widget) and commit the
pictures with that change. The full check neither writes nor compares them.

## Check with the sanitizers

```
python3 tools/check.py sanitize
```

Run it before the review of a ticket that changes C code. It is not part of `python3 tools/check.py`;
GitHub runs it as a job of its own beside that one.

It builds the image `pi-touch-display-light:sanitize` (`tools/check/sanitize/Dockerfile`): the app with
the scripted finger and LVGL, compiled with AddressSanitizer, its leak detection, and
UndefinedBehaviorSanitizer (also `float-cast-overflow`). It is on Debian, not Alpine, because the
sanitizers need glibc; the sources, LVGL and the fonts are those of the app's own build stage. With that
build it draws every picture of the step `render` and runs every case of `tools/test_touch.py`. It does
not compare pictures and holds nothing against the budgets. The mock test and the editor API are not run
with it.

Any report ends the app at once with an exit code that is not 0, so the picture or the case fails and the
whole log of the app is printed. The renders stop at the first picture that fails; the cases all run.

### Reading a report

- `ERROR: AddressSanitizer: heap-buffer-overflow` (or `stack-`, `global-buffer-overflow`,
  `heap-use-after-free`): the first stack below it is the wrong access, its top line in our sources the
  place to look at. `freed by thread ...` and `previously allocated by thread ...` say who freed and who
  allocated the memory. The shadow bytes at the end can be skipped.
- `file.c:LINE:COL: runtime error: ...`: undefined behaviour, such as a NaN cast to `int`, a signed
  overflow or a misaligned or null pointer. The stack follows.
- `ERROR: LeakSanitizer: detected memory leaks`: printed when the app ends, with the stack of each
  allocation that nothing points to any more.

To repeat one report, run the case (`python3 tools/test_touch.py --image pi-touch-display-light:sanitize
--verbose "name of the case"`), or for a picture run the image as under "Render a single picture" with the
layout and the `env` of the case.

A fault in our code is fixed, not suppressed. A report inside LVGL, cJSON or libcurl that the app does not
cause gets a suppression with the reason beside it.

## Fuzzing: random input for the parsers

```
python3 tools/check.py fuzz                 every target for 60 s, except those left out
python3 tools/check.py fuzz 600 ws web      these two, ten minutes each
```

Run it after a change to one of the source files below. It is not part of `python3 tools/check.py`. On GitHub
`.github/workflows/fuzz.yaml` runs it for a minute with every push that touches the app's sources, and for ten
minutes once a week.

It builds the image `pi-touch-display-light:fuzz` (`tools/check/fuzz/Dockerfile`: Debian, clang with libFuzzer, the
app's sources from its own build stage) and runs the targets, several at a time. Each feeds one source file with
inputs that libFuzzer makes from the seeds in `tools/check/fuzz/corpus/`, keeping those that reach new code. A report
of AddressSanitizer, its leak detection or UndefinedBehaviorSanitizer fails the target, and so does an input that
takes longer than 10 s or a broken rule of the target itself (`fuzz_require`).

| Target | What an input is |
|---|---|
| `ws` | What Home Assistant sends on the connection, the answer to the upgrade request included |
| `ha` | The messages of Home Assistant after the login, one in each line |
| `config` | A JSON file, read as app options, as a layout the editor saves and as `trips.json` |
| `web` | One HTTP request to the editor |
| `places` | The category, then the answers of the map servers and of Wikipedia, one in each line |

The comment at the top of a target says the rest. Not covered: the drawing of what was read (the widgets are
stand-ins), memory that is read before it is written (no sanitizer here sees that), faults inside cJSON that only
instrumented code would show, and input longer than 16 KiB.

A target with a known finding cannot pass. It is named with its ticket in `tools/check/fuzz/left_out.json` and in
the comment of the workflow, and runs only when it is named in the command. The ticket that fixes the finding
takes it off both, and the input becomes a seed.

### When something is found

The output holds the report with its stack (see "Reading a report" above) and the place where the input was kept: in a
new folder for temporary files, or in the one given with `--out DIR`. On GitHub it is the artifact `fuzz-inputs` of the
run, kept for 90 days. Everybody who is logged in to GitHub can read both.

```
python3 tools/fuzz.py --replay FILE TARGET
```

gives the input to the target again and shows the log of the app with it. It uses the image as it is; after a change to the
app build it again first (`python3 tools/check.py fuzz 1 TARGET`).

- A finding in the app becomes a ticket, with the target, the input (as text or hex) and the stack. Say whether it can be
  reached in the running app and from whom. It is not fixed in passing, and a target is not changed so that it no longer
  finds it.
- A target stops at its first finding; the next one shows only when that is fixed. To look for more, fix it in a copy
  of the repository outside it and run the command there. The images are shared: build them again from the repository
  afterwards.
- The same input can take a while to be found again, so a run that passes does not show that a finding is gone. The
  replay does.

### Add a target or a seed

A seed is a file in `tools/check/fuzz/corpus/TARGET/`, written by hand, with invented names and the neutral test
position only. Add one for every new form of input a parser learns to read.

A target is `tools/check/fuzz/NAME.c` and is found by its name, which is the name of the source file it tests. It includes
that file (and its parts `NAME_*.c`), so that it reaches static functions and can put a stand-in in the place of a socket (`peer.h`), a file, a
thread or the clock; `common.c` has the log. It starts every input from the same state, so that an input always
does the same. Then make sure that it tests something: put a fault into a copy of the app and see it found.

## Static analysis on GitHub (CodeQL)

CodeQL reads the code without running it. `.github/workflows/codeql.yaml` runs it on every push to
`main`, on pull requests and once a week: the C code of the app, the script of the editor and the Python
of `tools/`. It is not part of `python3 tools/check.py` and there is nothing to run locally.

The results are on GitHub under Security, Code scanning. A finding becomes a ticket like any other fault:
its cause is looked at first, and it is fixed or, with the reason, dismissed there.

For C, CodeQL reads only what is compiled while it watches. The workflow therefore builds the app on the
Ubuntu runner, with LVGL built before the analysis starts, so that LVGL's sources are not analysed. This
is not the release build (Alpine, `Dockerfile`).

## Build

```
docker build -q -t pi-touch-display-light:dev pi_touch_display_light
```

The build uses `-Wall -Wextra`. Leave no warnings: `tools/check.py` fails on them.

## Render a single picture

For your own layout, or a state the fixed layouts do not show. The app can draw into a PNG
instead of a display. Put an options file and the output in a scratch directory outside the
repository (`$S` below).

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

- `--press ENTITY_ID`: once the panel is built (and had two seconds to connect), click the
  switch widget or footer button of this entity, so the real click handler runs. One with a hold
  time takes it as a completed hold. Without a connection, `--demo` included, the handler sends nothing.
- `--states`: at the end, print `State: entity_id = state` for every entity with a state.
- Every snapshot run ends with `Peak memory: N kB` (`VmHWM`), which the budgets step reads.

`--press` and `--states` are test aids and exist only together with `--snapshot`.

Look at the picture. A render that nobody looked at is not a verification.

## Test against a mock Home Assistant

```
python3 tools/test_app.py
```

Builds the image, starts the mock server, runs the app against it and prints `PASS` or `FAIL`
for connection, entity updates, a service call (from a tap and from a button with a hold time), hold times that are not a number from 0 to 5, the forecast and energy requests, invalid and
padded entity ids, and (in runs of their own) the entities a widget for one device subscribes and a refused subscription; the exit code is 0 only when all
pass. `--no-build` uses the image as it is, `--verbose` shows the app
log. It needs nothing beyond "What you need".

The mock (`tools/mock_ha.py`) also runs on its own, for example to work on the editor or to
look at the panel with live data:

```
python3 tools/mock_ha.py --port 8123
```

Then give the container `--network host -e PTDL_HA_HOST=127.0.0.1 -e PTDL_HA_PORT=8123 -e
SUPERVISOR_TOKEN=mock-token`. It prints every command it receives. Its entities are at the top
of the file; when the app starts to use another part of the API, teach the mock in the same
commit.

## Test what a touch does

```
python3 tools/check.py touch                    all cases
python3 tools/check.py touch "slide off"        the cases with this in their name
python3 tools/check.py touch --valgrind         the cases marked for valgrind, under it
```

A scripted finger drives LVGL's own touch handling, so that presses, holds, slides and scrolls take the same
way through the app as those of a real finger; only the touch device and the DRM call that switches the
display are missing. Each case is a snapshot run against the mock Home Assistant. It fails when the service
calls the mock receives are not exactly the expected ones in their order, when the script does not get to its
end, or when the app does not exit with 0. Under valgrind any error and any definite leak fails too.

The finger exists only in a test build, the image `pi-touch-display-light:touch`:
`tools/check/touch/Dockerfile` compiles the app again with `-DPTDL_FINGER=<path of finger.c>`. Without that
option nothing of it is in the executable. `tools/test_touch.py` runs the cases, eight at a time at most
(`--jobs N`); run directly it also builds the app's part (`--no-build` leaves that out), and has
`--list`, `--verbose` (the app log), `--out DIR` (for `shot`) and `--image NAME` (run another image with the
finger as it is, see "Check with the sanitizers").

### The script

Steps separated by `;`, each `<ms> <operation> [arguments]`, in the order of their times. The time counts
from the moment the panel is connected and drawn. On a slow machine a gap between two steps gets
longer, never shorter, and a step waits until LVGL has read what the finger did before it.

| Operation | Meaning |
|---|---|
| `down POINT` | The finger is put down. A point is a name from the panel's file, a name with an offset (`pump 0 -30`), or a pixel (`120 1100`) |
| `move POINT` | The finger, which is down, is now there |
| `up` | The finger is lifted |
| `tap POINT` | `down`, and `up` 80 ms later |
| `see TEXT`, `gone TEXT` | A label with this text in it is, or is not, on the panel. Waits up to 5 s for it, then fails. It does not notice when something covers the label |
| `off`, `on` | The display goes off, and on again, as after the idle time and by a waking touch |
| `stall MS` | The main loop is blocked for so long |
| `reload` | As after a save in the editor: the layout is read again, the connection made again |
| `rebuild` | Only the widgets are destroyed and built again; the connection stays, so a button could act at once |
| `mock state ENTITY STATE` | The entity changes by itself in Home Assistant |
| `mock attribute ENTITY` | Only an attribute of it changes |
| `mock drop` | The connection breaks |
| `timers` | Fails when the number of LVGL timers and animations is not that of the first `timers` |
| `shot NAME` | Writes `NAME.png` into the folder given with `--out`: to find points, or to see why a case fails |
| `end` | Does nothing; as the last step it says how long to wait for what must not come |

### Add a case

The cases are in `tools/check/touch/cases.json`:

| Key | Meaning |
|---|---|
| `name`, `panel`, `script` | Required. The panel is a file beside it, `switches`, `trip` or `places`, with the layout and the names of its points |
| `calls` | Required. The service calls expected, in order, as `"homeassistant.toggle switch.mock_pump"`; `[]` for none |
| `ignore_calls` | `true`: the mock accepts a call, but nothing changes, so the button keeps waiting |
| `demo` | `true`: demo data, without the mock and without any network. Required for a panel with a places widget, which would otherwise ask real servers |
| `valgrind` | `true`: also part of `touch --valgrind`. Give its steps time, everything takes longer there |
| `note` | Shown when the case fails. Names the ticket when the case describes behaviour that is in question; whoever changes the behaviour changes the case with it |

- "Nothing was sent" is also what a finger that misses the button gives. Every point used in such a case must be
  used in one that expects a call or a text as well.
- Keep 200 ms or more between a moment and the limit it is about (800 ms for a hold of 1 s that must not
  complete): the cases run side by side, on a machine that may be busy.
- Changing a layout moves its points. Add widgets at the end, and look at a `shot` after it.

## Environment variables for development

| Variable | Effect |
|---|---|
| `PTDL_PANEL_FILE`, `PTDL_TRIP_FILE` | Where the editor layout and the trip meter state are stored (default `/data/...`) |
| `PTDL_RUNS_FILE` | Where the record of runs is stored (default `/data/runs.log`); a snapshot writes one only when this is set |
| `PTDL_FONT_DIR` | Where the fonts are |
| `PTDL_HA_HOST`, `PTDL_HA_PORT`, `SUPERVISOR_TOKEN` | Connect to a mock Home Assistant instead of the Supervisor |
| `PTDL_WEB_PORT`, `PTDL_WEB_ANY` | Editor port; accept any peer instead of only ingress |
| `PTDL_TEST_POSITION=lat,lon` | Position for the places widget instead of the entity |
| `PTDL_TEST_CATEGORY=N` | Places category shown at start (0 to 6) |
| `PTDL_DEMO_DETAIL=1` | Places: open the details of the first place |
| `PTDL_FINGER_SCRIPT` | Test build with the scripted finger only: its steps, with points as pixels and without `tap` |
| `PTDL_TEST_HOLD=N` | Snapshot only: draws the bar of every button with a hold time at N percent (0 to 100) |

Tests of the places widget against the real services use a neutral position, never a real
one: `PTDL_TEST_POSITION=49.41,8.69`. Keep such tests few; the servers are run by volunteers.

## Checks before a commit

`python3 tools/check.py` (above), before a ticket goes to review and at a review. For a change that touches only tickets or documentation,
`python3 tools/tickets.py check` is enough.

## Debugging

- The log is the app's stdout. Every start, stop, connection change and failure writes a line;
  the heartbeat `Alive: uptime ..., RSS ..., loops` appears once a minute. When a fault leaves
  no line, adding the line is the first fix.
- Lifetime errors (widgets, timers, panel reload): build the debug variant inside the build
  stage of the Dockerfile and run it under valgrind with `--snapshot ... --demo --run 40`
  while saving layouts through the editor API.
- Connection behaviour: run the app against the mock server (above) and stop, restart or
  change the mock.

## What cannot be checked here

Real DRM output, the touch device (what the app does with a touch is checked, see above), display power, the Supervisor, ingress inside Home Assistant, memory
use on the device. Name these in the ticket's Verification section as checks for the
maintainer.
