#!/usr/bin/env python3
"""Builds the app and checks everything that can be checked without the device.

    python3 tools/check.py [--quick]
    python3 tools/check.py [--quick] render DIR
    python3 tools/check.py [--quick] pictures
    python3 tools/check.py [--quick] touch [--valgrind] [CASE ...]
    python3 tools/check.py [--quick] sanitize
    python3 tools/check.py [--quick] fuzz [--out DIR] [SECONDS] [TARGET ...]

One PASS, WARN or FAIL line per step, exit code 0 only when none fails. `render` only writes the pictures
of all layouts in tools/check/layouts and of the cases in tools/check/cases.json to DIR, with the
clock fixed, so that two runs of the same code give byte-identical files. `pictures` writes the
pictures of the README to docs/images. `touch` only runs the scripted finger (tools/test_touch.py).
`sanitize` draws the same pictures and runs all cases of the finger with a build that has AddressSanitizer and
UndefinedBehaviorSanitizer (tools/check/sanitize); it is not part of the full run.
`fuzz` feeds the parsers that read input from outside with random input (tools/fuzz.py), each TARGET for SECONDS;
it is not part of the full run either.
The limits for program size and memory use are in
tools/check/budgets.json, as are those for the length of files; raising one is a decision of the
planner (docs/development/workflow.md).
--quick uses the app image as it is, if there is one, and leaves the step touch out of a full run. With
`sanitize` and `fuzz` it uses the build stage of the app as it is.

Needs Docker on Linux. Standard library only.
"""
import argparse
import glob
import json
import os
import re
import struct
import subprocess
import sys
import tarfile
import tempfile
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
APP = os.path.join(ROOT, "pi_touch_display_light")
CHECK = os.path.join(ROOT, "tools", "check")
APP_IMAGE = "pi-touch-display-light:dev"            # also named in check/Dockerfile and test_app.py
CHECK_IMAGE = "pi-touch-display-light:check"
BUILD_IMAGE = "pi-touch-display-light:build"        # the build stage of the app's Dockerfile
SANITIZE_IMAGE = "pi-touch-display-light:sanitize"
FUZZ_IMAGE = "pi-touch-display-light:fuzz"          # also named in fuzz.py
CONFIG_C = os.path.join(APP, "src", "config.c")     # names the widget types
CASES = os.path.join(CHECK, "cases.json")           # states that a layout alone does not show
CASE_KEYS = {"name", "layout", "tab", "size", "env", "trips"}
SIZE = (720, 1280)                                  # the app's default
BLANK = 0.99                                        # a picture is blank when one colour covers this much
IMAGES = os.path.join(ROOT, "docs", "images")       # the pictures of the README, written by `pictures`
README_PICTURES = (                                 # file there, picture of `render`, rows kept (None: all)
    ("weather.png", "english-tab0.png", None),
    ("controls.png", "english-tab1.png", None),
    ("energy.png", "english-tab2.png", None),
    ("places.png", "english-tab3.png", None),
    ("power-bank.png", "power_en-tab0.png", 344),   # just below the widget's card
)
BUDGETS = os.path.join(CHECK, "budgets.json")
ARCHITECTURE = "docs/development/architecture.md"   # the map that has to name every source file
LINE_DIRS = ("pi_touch_display_light/src", "pi_touch_display_light/web", "tools")
LINE_SUFFIXES = (".c", ".h", ".html", ".py")        # the files whose length has a limit
EXECUTABLE = "usr/bin/pi-touch-display-light"       # in the app image
PEAKS = {}                                          # picture name: peak memory, filled by the render step

# The moment every picture is taken at. An absolute time freezes the clock; the monotonic clock,
# which drives LVGL and the app's timers, keeps running.
FAKE_TIME = "2026-06-15 12:34:56"
FAKE_EPOCH = 1781519696                             # FAKE_TIME in TIME_ZONE, to see that faking works
TIME_ZONE = "Europe/Berlin"
FAKE_ENV = ["-e", f"TZ={TIME_ZONE}", "-e", "LD_PRELOAD=/usr/lib/faketime/libfaketime.so.1",
            "-e", f"FAKETIME={FAKE_TIME}", "-e", "FAKETIME_DONT_FAKE_MONOTONIC=1"]


class Failed(Exception):
    """A step did not pass; the message says why."""


class Warned(list):
    """What a step that passed returns when something needs attention: the lines to print."""


def run(cmd, timeout=600):
    """Runs a command and returns its output; raises Failed when it does not succeed."""
    try:
        done = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                              errors="replace", timeout=timeout)
    except subprocess.TimeoutExpired:
        raise Failed(f"{' '.join(cmd)}\ndid not finish within {timeout} s")
    except OSError as e:
        raise Failed(f"cannot run {cmd[0]}: {e}")
    if done.returncode != 0:
        raise Failed(f"{done.stdout.rstrip()}\nexit code {done.returncode}: {' '.join(cmd)}")
    return done.stdout


def docker_run(args, timeout=120):
    """`docker run --rm`, removing the container also when it has to be given up."""
    name = f"ptdl-check-{os.getpid()}"
    try:
        return run(["docker", "run", "--rm", "--name", name] + args, timeout)
    except Failed:
        subprocess.run(["docker", "rm", "-f", name], capture_output=True)
        raise


def build(quick):
    """The app image, and on top of it the test image. The latter is always built (from the cache
    mostly), so that it cannot lag behind the app image. Fails on compiler warnings."""
    have = all(subprocess.run(["docker", "image", "inspect", image], capture_output=True).returncode == 0
               for image in (APP_IMAGE, BUILD_IMAGE))
    if not quick or not have:
        run(["docker", "build", "-q", "--target", "build", "-t", BUILD_IMAGE, APP])
        run(["docker", "build", "-q", "-t", APP_IMAGE, APP])
    run(["docker", "build", "-q", "-t", CHECK_IMAGE, CHECK])
    check_warnings()


def check_warnings():
    """Compiles the app's own sources once more in the build stage and fails on a warning. The
    output of `docker build` cannot be used: a step taken from the cache prints nothing."""
    # LVGL stays compiled, only what is touched is built again
    log = docker_run(["--network", "none", BUILD_IMAGE, "sh", "-c",
                      'find src -name "*.c" -exec touch {} + && '
                      "cmake --build build -j2 --target pi-touch-display-light 2>&1"], 600)
    sources = glob.glob(os.path.join(APP, "src", "**", "*.c"), recursive=True)
    missing = [name for name in sorted(os.path.relpath(f, APP) for f in sources) if f"/{name}.o" not in log]
    if missing:                                     # without this, an unread log would pass
        raise Failed(f"not compiled, so not checked for warnings: {', '.join(missing)} "
                     "(a new source file needs a build without --quick)")
    # Warnings located in LVGL's headers, also those met while compiling the app, are not ours
    warnings = list(dict.fromkeys(line for line in log.splitlines()        # each once, not per source file
                                  if "warning:" in line and not line.startswith("/lvgl/")))
    if warnings:
        raise Failed("\n".join(["compiler warnings in the app's sources:"] + warnings))


def build_from_stage(quick, image, dockerfile, context):
    """A test image on top of the build stage of the app's Dockerfile, which holds LVGL and the sources."""
    if not quick or subprocess.run(["docker", "image", "inspect", BUILD_IMAGE], capture_output=True).returncode != 0:
        run(["docker", "build", "-q", "--target", "build", "-t", BUILD_IMAGE, APP])
    run(["docker", "build", "-q", "-t", image, "-f", os.path.join(CHECK, dockerfile), context], 1200)


def build_sanitize(quick):
    build_from_stage(quick, SANITIZE_IMAGE, "sanitize/Dockerfile", CHECK)


def build_fuzz(quick):
    build_from_stage(quick, FUZZ_IMAGE, "fuzz/Dockerfile", os.path.join(CHECK, "fuzz"))


def read_picture(path):
    """(width, height) and the pixel rows, each led by its filter byte, of a picture the app wrote."""
    with open(path, "rb") as f:
        data = f.read()
    # The app writes a fixed, simple PNG: 8-bit RGB, no filtering (png_out.c)
    pos, size, packed = 8, None, b""
    while data[:8] == b"\x89PNG\r\n\x1a\n" and pos + 8 <= len(data):
        length, kind = struct.unpack("!I4s", data[pos:pos + 8])
        chunk = data[pos + 8:pos + 8 + length]
        if kind == b"IHDR":
            size = struct.unpack("!II", chunk[:8])
        elif kind == b"IDAT":
            packed += chunk
        pos += 12 + length
    try:
        return size, zlib.decompress(packed)
    except zlib.error as e:
        raise Failed(f"{path}: broken picture ({e})")


def check_picture(path, expected):
    """Raises Failed unless the file is a picture of the expected size that shows something."""
    if not os.path.isfile(path):
        raise Failed(f"no picture was written: {path}")
    size, raw = read_picture(path)
    if size != expected:
        raise Failed(f"{path}: size is {size}, expected {expected}")
    width, height = expected
    stride = 1 + 3 * width
    if len(raw) != stride * height:
        raise Failed(f"{path}: picture data is incomplete")
    colours = {}
    for row in range(0, len(raw), stride):
        for x in range(row + 1, row + stride, 3):
            colour = raw[x:x + 3]
            colours[colour] = colours.get(colour, 0) + 1
    if max(colours.values()) >= BLANK * width * height:
        raise Failed(f"{path}: the picture is blank")


def load_json(path):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except ValueError as e:
        raise Failed(f"{path}: not valid JSON: {e}")


def load_layouts():
    """{name: (path, content)} of all layouts."""
    paths = sorted(glob.glob(os.path.join(CHECK, "layouts", "*.json")))
    if not paths:
        raise Failed("no layouts in tools/check/layouts")
    return {os.path.splitext(os.path.basename(path))[0]: (path, load_json(path)) for path in paths}


def check_widget_types(layouts):
    """Raises Failed when a widget type that config.c accepts is in no layout."""
    with open(CONFIG_C, encoding="utf-8") as f:
        table = re.search(r"static const char \* types\[\] = \{([^}]*)\};", f.read())
    types = re.findall(r'"([^"]+)"', table.group(1)) if table else []
    if not types:
        raise Failed(f"{CONFIG_C}: the list of widget types (types[]) was not found")
    used = {widget.get("type") for path, layout in layouts.values() for widget in layout.get("widgets", [])}
    missing = [name for name in types if name not in used]
    if missing:
        raise Failed(f"widget type(s) in no layout of tools/check/layouts: {', '.join(missing)}")


def load_cases(layouts):
    cases = load_json(CASES)
    for case in cases:
        unknown = set(case) - CASE_KEYS
        if unknown or "name" not in case or case.get("layout") not in layouts:
            raise Failed(f"{CASES}: a case needs a name and an existing layout and may only have "
                         f"the keys {', '.join(sorted(CASE_KEYS))}: {case}")
    return cases


def render_tab(layout, tab, out_dir, name, case, tmp, image):
    """Writes out_dir/name from one tab of a layout, in the state a case asks for; returns the
    app log."""
    path = os.path.join(out_dir, name)
    if os.path.exists(path):
        os.remove(path)                             # an old picture must not count
    size, mounts, args = SIZE, [], []
    env = [arg for key, value in case.get("env", {}).items() for arg in ("-e", f"{key}={value}")]
    if "size" in case:
        size = tuple(int(n) for n in case["size"].split("x"))
        args = ["--size", case["size"]]
    if "trips" in case:                             # the stored state of the trip meters
        trips = os.path.join(tmp, "trips.json")
        with open(trips, "w", encoding="utf-8") as f:
            json.dump(case["trips"], f)
        mounts = ["-v", f"{trips}:/trips.json:ro"]
        env += ["-e", "PTDL_TRIP_FILE=/trips.json"]
    # --network none: demo data only, and the places widget must never ask a real server
    log = docker_run(["--network", "none", "--user", f"{os.getuid()}:{os.getgid()}"] + FAKE_ENV + env + mounts +
                     ["-v", f"{layout}:/layout.json:ro", "-v", f"{out_dir}:/out", image,
                      "pi-touch-display-light", "--snapshot", f"/out/{name}", "--options", "/layout.json",
                      "--demo", "--tab", str(tab)] + args)
    log = re.sub(r"^\d\d:\d\d:\d\d ", "", log, flags=re.M)      # the app's lines start with the time
    # The app carries on past what it cannot read; for a test layout that is a failure
    if any(line.startswith("Options:") for line in log.splitlines()):
        raise Failed(f"{layout}: the app did not accept the layout or the trip file\n{log.rstrip()}")
    check_picture(path, size)
    return log


def same_file(a, b):
    with open(a, "rb") as f, open(b, "rb") as g:
        return f.read() == g.read()


def render(out_dir, image=CHECK_IMAGE):
    """One picture per tab of every layout, then those of the cases, drawn by the app in `image`; returns for each
    the peak memory in KiB the app reported (None when it did not)."""
    out_dir = os.path.abspath(out_dir)
    os.makedirs(out_dir, exist_ok=True)
    layouts = load_layouts()
    check_widget_types(layouts)
    cases = load_cases(layouts)
    seen = docker_run(FAKE_ENV + [image, "date", "+%s"]).strip()
    if seen != str(FAKE_EPOCH):
        raise Failed(f"the clock is not fixed: the test container says {seen}, expected {FAKE_EPOCH}")
    peaks = {}
    plain = [{"name": stem, "layout": stem} for stem in layouts]
    with tempfile.TemporaryDirectory() as tmp:
        for case in plain + cases:
            layout = layouts[case["layout"]][0]
            every_tab = "tab" not in case
            tabs, tab = 1, case.get("tab", 0)
            while tab < tabs or not every_tab:
                name = f"{case['name']}-tab{tab}.png" if every_tab else f"{case['name']}.png"
                if name in peaks:
                    raise Failed(f"two pictures would be named {name}")
                log = render_tab(layout, tab, out_dir, name, case, tmp, image)
                peak = re.search(r"^Peak memory: (\d+) kB$", log, re.M)
                peaks[name] = int(peak.group(1)) if peak else None
                if not every_tab:
                    # A case that looks like the plain layout does not show its state
                    usual = f"{case['layout']}-tab{tab}.png"
                    if same_file(os.path.join(out_dir, name), os.path.join(out_dir, usual)):
                        raise Failed(f"{name}: same picture as {usual}, the case had no effect")
                    break
                found = re.search(r"^Layout: (\d+) tab\(s\)", log, re.M)
                if not found:
                    raise Failed(f"{layout}: the app did not say how many tabs it has\n{log.rstrip()}")
                tabs, tab = int(found.group(1)), tab + 1
    return peaks


def write_picture(path, width, rows):
    """Writes pixel rows as read_picture returns them into a compressed 8-bit RGB PNG."""
    def chunk(kind, data):
        return struct.pack("!I", len(data)) + kind + data + struct.pack("!I", zlib.crc32(kind + data))
    header = struct.pack("!IIBBBBB", width, len(rows) // (1 + 3 * width), 8, 2, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) +
                chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def pictures():
    """Renders as `render` does and writes the pictures of the README; returns their size."""
    total = 0
    with tempfile.TemporaryDirectory() as tmp:
        render(tmp)
        os.makedirs(IMAGES, exist_ok=True)
        for name, source, keep in README_PICTURES:
            (width, height), rows = read_picture(os.path.join(tmp, source))
            path = os.path.join(IMAGES, name)
            write_picture(path, width, rows[:(keep or height) * (1 + 3 * width)])
            total += os.path.getsize(path)
    return f"{len(README_PICTURES)} pictures in {os.path.relpath(IMAGES, ROOT)}, {total / 1024:.0f} KiB"


def step_render():
    with tempfile.TemporaryDirectory() as tmp:
        PEAKS.update(render(tmp))
    return f"{len(PEAKS)} pictures"


def step_render_sanitize():
    with tempfile.TemporaryDirectory() as tmp:
        return f"{len(render(tmp, SANITIZE_IMAGE))} pictures"


def image_sizes():
    """Sizes in KiB of the stripped executable and of all files in the app image. Counted from an
    export of the file system: what `docker image inspect` calls the size depends on how the host
    stores images."""
    container = run(["docker", "create", APP_IMAGE]).split()[-1]
    try:
        with tempfile.TemporaryDirectory() as tmp:
            archive = os.path.join(tmp, "image.tar")
            run(["docker", "export", "-o", archive, container])
            with tarfile.open(archive) as tar:
                files = {m.name: m.size for m in tar if m.isfile()}
    finally:
        subprocess.run(["docker", "rm", "-f", container], capture_output=True)
    if EXECUTABLE not in files:
        raise Failed(f"/{EXECUTABLE} is not in the image {APP_IMAGE}")
    return round(files[EXECUTABLE] / 1024), round(sum(files.values()) / 1024)


def step_budgets():
    """Holds program size and memory use against the limits in BUDGETS."""
    try:
        with open(BUDGETS, encoding="utf-8") as f:
            budgets = json.load(f)
        limits = {key: int(budgets[key]["limit"]) for key in ("executable_kib", "image_kib", "peak_memory_kib")}
    except (ValueError, KeyError, TypeError) as e:
        raise Failed(f"{BUDGETS}: cannot read the limits: {e!r}")
    executable, image = image_sizes()
    values = [("executable", "executable_kib", executable), ("image", "image_kib", image)]
    problems = []
    if not PEAKS:
        problems.append("peak memory not measured: the render step did not pass")
    elif None in PEAKS.values():
        problems.append("the app did not report its peak memory for: " +
                        ", ".join(name for name, kib in PEAKS.items() if kib is None))
    else:
        # The largest over all pictures, so that no layout has to be named as the largest one
        largest = max(PEAKS, key=PEAKS.get)
        values.append((f"peak memory ({largest})", "peak_memory_kib", PEAKS[largest]))
    problems += [f"{what}: {value} KiB, the limit is {limits[key]} KiB ({key})"
                 for what, key, value in values if value > limits[key]]
    if problems:
        raise Failed("\n".join(problems + [f"limits: {os.path.relpath(BUDGETS, ROOT)}; raising one is "
                                           "a decision of the planner, not of a builder"]))
    return ", ".join(f"{what} {value} of {limits[key]} KiB" for what, key, value in values)


def step_mock():
    run([sys.executable, os.path.join(ROOT, "tools", "test_app.py"), "--no-build", "--image", APP_IMAGE], 180)


TEST_TOUCH = [sys.executable, os.path.join(ROOT, "tools", "test_touch.py"), "--no-build"]


def step_touch():
    return run(TEST_TOUCH).splitlines()[-1]         # "N of N cases passed in S s"


def step_touch_sanitize():
    return run(TEST_TOUCH + ["--image", SANITIZE_IMAGE], 900).splitlines()[-1]


def step_yaml():
    files = [os.path.relpath(f, ROOT) for pattern in ("*.yaml", "pi_touch_display_light/*.yaml", ".github/workflows/*.yaml")
             for f in sorted(glob.glob(os.path.join(ROOT, pattern)))]
    docker_run(["-v", f"{ROOT}:/w:ro", "-w", "/w", "alpine:3.22", "sh", "-c",
                'apk add -q yq && for f; do yq e . "$f" >/dev/null || { echo "in $f"; exit 1; }; done', "sh"] + files)
    return f"{len(files)} files"


def step_editor():
    with open(os.path.join(APP, "web", "editor.html"), encoding="utf-8") as f:
        scripts = re.findall(r"<script>(.*?)</script>", f.read(), re.S)
    if not scripts:
        raise Failed("no <script> block found in web/editor.html")
    with tempfile.TemporaryDirectory() as tmp:
        os.chmod(tmp, 0o755)
        with open(os.path.join(tmp, "editor.js"), "w", encoding="utf-8") as f:
            f.write("\n".join(scripts))
        docker_run(["-v", f"{tmp}:/w:ro", "node:22-alpine", "node", "--check", "/w/editor.js"])
    docker_run(["--network", "none", "-v", f"{CHECK}/editor.js:/editor.js:ro", "-v", f"{APP}/web/editor.html:/editor.html:ro",
                "node:22-alpine", "node", "/editor.js", "/editor.html"])


def step_tickets():
    run([sys.executable, os.path.join(ROOT, "tools", "tickets.py"), "check"])


def read_text(path):
    """The content of a file of the repository, named from its root."""
    with open(os.path.join(ROOT, path), encoding="utf-8") as f:
        return f.read()


def check_version():
    """The problems with the version: it has to be the same in all the places that hold it."""
    places = (("pi_touch_display_light/config.yaml", "version", r'^version: *"?([^"\s#]+)'),
              ("pi_touch_display_light/src/ptdl.h", "PTDL_VERSION", r'^#define +PTDL_VERSION +"([^"]*)"'),
              ("pi_touch_display_light/CHANGELOG.md", "first ## heading", r"^## +(.*?) *$"),
              ("docs/PROJECT.md", "## State (version ...) heading", r"^## State \(version ([^,)]*)"))
    found = []
    for path, what, pattern in places:
        match = re.search(pattern, read_text(path), re.M)
        found.append((path, what, match.group(1) if match else None))
    versions = {version for path, what, version in found}
    if len(versions) == 1 and None not in versions:
        return []
    return (["the version does not agree; write the same one in all four places:"] +
            [f"  {path}, {what}: {version or 'not found'}" for path, what, version in found])


def check_map():
    """The problems with the map: a source file of the app that it does not name."""
    text = read_text(ARCHITECTURE)
    problems = []
    for path in sorted(glob.glob(os.path.join(APP, "src", "**", "*.c"), recursive=True)):
        stem = os.path.splitext(os.path.basename(path))[0]
        # The file name with or without .c as a whole word: `ui_bar.c` or `ui_bar`, not `ui_bar.h`
        if not re.search(rf"(?<![\w-]){re.escape(stem)}(\.c)?(?![\w-]|\.\w)", text):
            problems.append(f"{os.path.relpath(path, ROOT)} is not named in {ARCHITECTURE}; add it to the map")
    return problems


def check_lengths():
    """A warning for every file that is longer than its limit in BUDGETS."""
    try:
        with open(BUDGETS, encoding="utf-8") as f:
            lines = json.load(f)["lines"]
        default = int(lines["default"])
        own = {path: int(entry["limit"]) for path, entry in lines["files"].items()}
    except (ValueError, KeyError, TypeError, AttributeError) as e:
        raise Failed(f"{BUDGETS}: cannot read the line limits: {e!r}")
    warnings = []
    for top in LINE_DIRS:
        for path in sorted(glob.glob(os.path.join(ROOT, top, "**", "*"), recursive=True)):
            if not path.endswith(LINE_SUFFIXES) or not os.path.isfile(path):
                continue
            name = os.path.relpath(path, ROOT)
            with open(path, "rb") as f:
                length = len(f.read().splitlines())
            limit = own.get(name, default)
            if length > limit:
                warnings.append(f"{name}: {length} lines, the limit is {limit}; split the file, or raise its "
                                f"limit in {os.path.relpath(BUDGETS, ROOT)} with a reason in the commit")
    return warnings


def step_rules():
    """The rules of the documents that can be checked: see check_version, check_map, check_lengths."""
    problems = check_version() + check_map()
    warnings = check_lengths()
    if problems:
        raise Failed("\n".join(problems + [f"warning: {line}" for line in warnings]))
    return Warned(warnings) if warnings else None


def report(name, step):
    """Runs a step and prints its line; returns whether it passed."""
    try:
        note = step()
    except (Failed, OSError) as e:
        print(f"FAIL  {name}")
        for line in str(e).splitlines():
            print(f"      {line}")
        return False
    if isinstance(note, Warned):
        print(f"WARN  {name}")
        for line in note:
            print(f"      {line}")
        return True
    print(f"PASS  {name}" + (f" ({note})" if note else ""), flush=True)
    return True


def main():
    parser = argparse.ArgumentParser(description="Check the app without the device")
    parser.add_argument("--quick", action="store_true", help="do not build the app image if there is one")
    sub = parser.add_subparsers(dest="mode")
    sub.add_parser("render", help="only write the pictures of all layouts and cases").add_argument("dir")
    sub.add_parser("pictures", help="only write the pictures of the README to docs/images")
    touch = sub.add_parser("touch", help="only run the cases of the scripted finger")
    touch.add_argument("--valgrind", action="store_true", help="under valgrind; without CASE those marked for it")
    touch.add_argument("case", nargs="*", help="part of the name of a case")
    sub.add_parser("sanitize", help="only run the renders and the scripted finger with the sanitizer build")
    fuzz = sub.add_parser("fuzz", help="only feed the parsers with random input")
    fuzz.add_argument("--out", metavar="DIR", help="where an input that fails is kept")
    fuzz.add_argument("args", nargs="*", metavar="[SECONDS] [TARGET ...]", help="see tools/fuzz.py --help")
    args = parser.parse_args()
    sys.stdout.reconfigure(line_buffering=True)

    if args.mode == "sanitize":                     # needs none of the app's images but its build stage
        if not report("sanitizer build", lambda: build_sanitize(args.quick)):
            return 1
        passed = [report(name, step) for name, step in (("render, sanitized", step_render_sanitize),
                                                        ("touch, sanitized", step_touch_sanitize))]
        return 0 if all(passed) else 1

    if args.mode == "fuzz":                         # needs none of the app's images but its build stage
        if not report("fuzz build", lambda: build_fuzz(args.quick)):
            return 1
        out = ["--out", args.out] if args.out else []
        return subprocess.run([sys.executable, os.path.join(ROOT, "tools", "fuzz.py")] + out + args.args).returncode

    built = report("build", lambda: build(args.quick))
    if args.mode == "render":
        return 0 if built and report("render", lambda: f"{len(render(args.dir))} pictures in {args.dir}") else 1

    if args.mode == "pictures":
        return 0 if built and report("pictures", pictures) else 1

    if args.mode == "touch":
        cases = (["--valgrind"] if args.valgrind else []) + ["--"] + args.case
        return subprocess.run(TEST_TOUCH + cases).returncode if built else 1

    passed = [built]
    if args.quick:
        print("SKIP  touch (--quick)")
    for name, step, needs_image in (("render", step_render, True), ("budgets", step_budgets, True),
                                    ("mock test", step_mock, True),
                                    *([] if args.quick else [("touch", step_touch, True)]),
                                    ("YAML files", step_yaml, False), ("editor script", step_editor, False),
                                    ("rules", step_rules, False),
                                    ("tickets", step_tickets, False)):
        if needs_image and not built:
            print(f"FAIL  {name}\n      not run: the build failed")
            passed.append(False)
        else:
            passed.append(report(name, step))
    return 0 if all(passed) else 1


if __name__ == "__main__":
    sys.exit(main())
