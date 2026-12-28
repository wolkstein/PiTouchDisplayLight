#!/usr/bin/env python3
"""Builds the app and checks everything that can be checked without the device.

    python3 tools/check.py [--quick]
    python3 tools/check.py [--quick] render DIR

One PASS or FAIL line per step, exit code 0 only when all pass. `render` only writes the pictures
of all layouts in tools/check/layouts to DIR, with the clock fixed, so that two runs of the same
code give byte-identical files. The limits for program size and memory use are in
tools/check/budgets.json; raising one is a decision of the planner (docs/development/workflow.md).
--quick uses the app image as it is, if there is one.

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
SIZE = (720, 1280)
BLANK = 0.99                                        # a picture is blank when one colour covers this much
BUDGETS = os.path.join(CHECK, "budgets.json")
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
    mostly), so that it cannot lag behind the app image."""
    if not quick or subprocess.run(["docker", "image", "inspect", APP_IMAGE], capture_output=True).returncode != 0:
        run(["docker", "build", "-q", "-t", APP_IMAGE, APP])
    run(["docker", "build", "-q", "-t", CHECK_IMAGE, CHECK])


def check_picture(path):
    """Raises Failed unless the file is a picture of the right size that shows something."""
    if not os.path.isfile(path):
        raise Failed(f"no picture was written: {path}")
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
    if size != SIZE:
        raise Failed(f"{path}: size is {size}, expected {SIZE}")
    try:
        raw = zlib.decompress(packed)
    except zlib.error as e:
        raise Failed(f"{path}: broken picture ({e})")
    stride = 1 + 3 * SIZE[0]
    if len(raw) != stride * SIZE[1]:
        raise Failed(f"{path}: picture data is incomplete")
    colours = {}
    for row in range(0, len(raw), stride):
        for x in range(row + 1, row + stride, 3):
            colour = raw[x:x + 3]
            colours[colour] = colours.get(colour, 0) + 1
    if max(colours.values()) >= BLANK * SIZE[0] * SIZE[1]:
        raise Failed(f"{path}: the picture is blank")


def render_tab(layout, tab, out_dir, name):
    """Writes out_dir/name from one tab of a layout; returns the app log."""
    path = os.path.join(out_dir, name)
    if os.path.exists(path):
        os.remove(path)                             # an old picture must not count
    # --network none: demo data only, and the places widget must never ask a real server
    log = docker_run(["--network", "none", "--user", f"{os.getuid()}:{os.getgid()}"] + FAKE_ENV +
                     ["-v", f"{layout}:/layout.json:ro", "-v", f"{out_dir}:/out", CHECK_IMAGE,
                      "pi-touch-display-light", "--snapshot", f"/out/{name}", "--options", "/layout.json",
                      "--demo", "--tab", str(tab)])
    # The app carries on past what it cannot read; for a test layout that is a failure
    if any(line.startswith("Options:") for line in log.splitlines()):
        raise Failed(f"{layout}: the app did not accept the layout\n{log.rstrip()}")
    check_picture(path)
    return log


def render(out_dir):
    """One picture per tab of every layout; returns for each the peak memory in KiB the app
    reported (None when it did not)."""
    out_dir = os.path.abspath(out_dir)
    os.makedirs(out_dir, exist_ok=True)
    seen = docker_run(FAKE_ENV + [CHECK_IMAGE, "date", "+%s"]).strip()
    if seen != str(FAKE_EPOCH):
        raise Failed(f"the clock is not fixed: the test container says {seen}, expected {FAKE_EPOCH}")
    layouts = sorted(glob.glob(os.path.join(CHECK, "layouts", "*.json")))
    if not layouts:
        raise Failed("no layouts in tools/check/layouts")
    peaks = {}
    for layout in layouts:
        try:
            with open(layout, encoding="utf-8") as f:
                json.load(f)
        except ValueError as e:
            raise Failed(f"{layout}: not valid JSON: {e}")
        stem = os.path.splitext(os.path.basename(layout))[0]
        tabs, tab = 1, 0
        while tab < tabs:
            name = f"{stem}-tab{tab}.png"
            log = render_tab(layout, tab, out_dir, name)
            peak = re.search(r"^Peak memory: (\d+) kB$", log, re.M)
            peaks[name] = int(peak.group(1)) if peak else None
            found = re.search(r"^Layout: (\d+) tab\(s\)", log, re.M)
            if not found:
                raise Failed(f"{layout}: the app did not say how many tabs it has\n{log.rstrip()}")
            tabs, tab = int(found.group(1)), tab + 1
    return peaks


def step_render():
    with tempfile.TemporaryDirectory() as tmp:
        PEAKS.update(render(tmp))
    return f"{len(PEAKS)} pictures"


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


def step_tickets():
    run([sys.executable, os.path.join(ROOT, "tools", "tickets.py"), "check"])


def report(name, step):
    """Runs a step and prints its line; returns whether it passed."""
    try:
        note = step()
    except (Failed, OSError) as e:
        print(f"FAIL  {name}")
        for line in str(e).splitlines():
            print(f"      {line}")
        return False
    print(f"PASS  {name}" + (f" ({note})" if note else ""), flush=True)
    return True


def main():
    parser = argparse.ArgumentParser(description="Check the app without the device")
    parser.add_argument("--quick", action="store_true", help="do not build the app image if there is one")
    sub = parser.add_subparsers(dest="mode")
    sub.add_parser("render", help="only write the pictures of all layouts").add_argument("dir")
    args = parser.parse_args()
    sys.stdout.reconfigure(line_buffering=True)

    built = report("build", lambda: build(args.quick))
    if args.mode == "render":
        return 0 if built and report("render", lambda: f"{len(render(args.dir))} pictures in {args.dir}") else 1

    passed = [built]
    for name, step, needs_image in (("render", step_render, True), ("budgets", step_budgets, True),
                                    ("mock test", step_mock, True),
                                    ("YAML files", step_yaml, False), ("editor script", step_editor, False),
                                    ("tickets", step_tickets, False)):
        if needs_image and not built:
            print(f"FAIL  {name}\n      not run: the build failed")
            passed.append(False)
        else:
            passed.append(report(name, step))
    return 0 if all(passed) else 1


if __name__ == "__main__":
    sys.exit(main())
