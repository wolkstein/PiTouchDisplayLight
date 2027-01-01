#!/usr/bin/env python3
"""Moves a scripted finger over the panel and checks which service calls arrive.

    python3 tools/test_touch.py [--no-build] [--image NAME] [--valgrind] [--jobs N] [--out DIR] [--verbose] [--list] [CASE ...]

Runs a test build of the app, which has the finger of tools/check/touch/finger.c, against the mock Home
Assistant. The cases are in tools/check/touch/cases.json, the panels they touch beside it; both are
described in docs/development/building.md. A CASE is a part of a name; without one all cases run, with
--valgrind those marked for it. --image runs another image with the finger as it is, such as the sanitizer build
of `tools/check.py sanitize`. Exit code 0 only when all pass.

Needs Docker on Linux (the containers use the host network). Standard library only.
"""
import argparse
import concurrent.futures
import json
import os
import re
import subprocess
import sys
import tempfile
import threading
import time

sys.dont_write_bytecode = True      # leave no __pycache__ in the repository
import mock_ha  # noqa: E402

TOOLS = os.path.dirname(os.path.abspath(__file__))
APP = os.path.join(TOOLS, "..", "pi_touch_display_light")
TOUCH = os.path.join(TOOLS, "check", "touch")
BUILD_IMAGE = "pi-touch-display-light:build"        # also named in check/touch/Dockerfile
IMAGE = "pi-touch-display-light:touch"
KEYS = {"name", "note", "panel", "script", "calls", "demo", "ignore_calls", "valgrind"}
TAP_MS = 80                                         # how long the finger of a `tap` stays down
VALGRIND = ["valgrind", "--quiet", "--error-exitcode=99", "--leak-check=full", "--show-leak-kinds=definite",
            "--errors-for-leak-kinds=definite"]


class Invalid(Exception):
    """A case or a panel is written wrongly; the message says how."""


def load(name):
    path = os.path.join(TOUCH, name)
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError) as e:
        raise Invalid(f"{path}: {e}")


def expand(script, points):
    """The script as the finger reads it: the named points as pixels, `tap` as `down` and `up`."""
    steps = []
    for step in script.split(";"):
        words = step.split()
        if len(words) < 2 or not words[0].isdigit():
            raise Invalid(f"\"{step.strip()}\" is not <ms> <operation> [arguments]")
        at, op, args = int(words[0]), words[1], words[2:]
        if op in ("tap", "down", "move"):
            if args and args[0] in points:
                dx, dy = (int(n) for n in args[1:]) if len(args) > 1 else (0, 0)
                args = [str(points[args[0]][0] + dx), str(points[args[0]][1] + dy)]
            if len(args) != 2 or not all(n.isdigit() for n in args):
                raise Invalid(f"\"{step.strip()}\" names no point of the panel")
        steps.append((at, "down" if op == "tap" else op, args))
        if op == "tap":
            steps.append((at + TAP_MS, "up", []))
    if [at for at, _, _ in steps] != sorted(at for at, _, _ in steps):
        raise Invalid("the times of the steps go backwards")
    return ";".join(" ".join([str(at), op] + args) for at, op, args in steps)


def load_cases():
    """The cases, each with its layout and the finished script."""
    cases, panels = load("cases.json"), {}
    for case in cases:
        if set(case) - KEYS or not {"name", "panel", "script", "calls"} <= set(case):
            raise Invalid(f"a case needs name, panel, script and calls and may only have the keys "
                          f"{', '.join(sorted(KEYS))}: {case}")
        panel = panels.setdefault(case["panel"], None) or load(case["panel"] + ".json")
        panels[case["panel"]] = panel
        # The places widget asks real servers unless it is in demo mode, which has no network here
        if not case.get("demo") and any(w.get("type") == "places" for w in panel["layout"]["widgets"]):
            raise Invalid(f"{case['name']}: a panel with a places widget needs \"demo\": true")
        try:
            case["steps"] = expand(case["script"], panel["points"])
        except (Invalid, ValueError) as e:
            raise Invalid(f"{case['name']}: {e}")
        case["layout"] = panel["layout"]
    if len({case["name"] for case in cases}) != len(cases):
        raise Invalid("two cases have the same name")
    return cases


def act(server, line):
    """What a `mock` step asks for. The app only logs the step; it happens here."""
    words = line.split()
    if words[0] == "state" and len(words) == 3:
        server.change(words[1], state=words[2])
    elif words[0] == "attribute" and len(words) == 2:
        server.change(words[1], attributes={"changed_by_the_test": True})
    elif words == ["drop"]:
        server.drop_clients()
    else:
        return f"unknown step: mock {line}"
    return None


def run_case(case, number, image, valgrind, out):
    """Runs one case; returns the list of problems, the app log and the seconds it took."""
    started, problems, log = time.monotonic(), [], []
    server = mock_ha.start()
    server.ignore_calls = case.get("ignore_calls", False)
    name = f"ptdl-touch-{os.getpid()}-{number}"
    with tempfile.TemporaryDirectory() as tmp:
        options = os.path.join(tmp, "options.json")
        with open(options, "w", encoding="utf-8") as f:
            json.dump(case["layout"], f)
        os.chmod(tmp, 0o755)
        env = {"PTDL_FINGER_SCRIPT": case["steps"], "PTDL_TRIP_FILE": "/tmp/trips.json", "TZ": mock_ha.TIME_ZONE}
        if not case.get("demo"):
            env.update({"PTDL_HA_HOST": "127.0.0.1", "PTDL_HA_PORT": str(server.server_address[1]),
                        "SUPERVISOR_TOKEN": server.token})
        cmd = (["docker", "run", "--rm", "--name", name, "--user", f"{os.getuid()}:{os.getgid()}",
                "--network", "none" if case.get("demo") else "host"] +
               [arg for key, value in env.items() for arg in ("-e", f"{key}={value}")] +
               ["-v", f"{options}:/options.json:ro"] + (["-v", f"{os.path.abspath(out)}:/out"] if out else []) + [image] +
               (VALGRIND if valgrind else []) +
               ["pi-touch-display-light", "--snapshot", "/tmp/panel.png", "--options", "/options.json"] +
               (["--demo"] if case.get("demo") else []))
        app = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
        give_up = threading.Timer(300 if valgrind else 90, subprocess.run, (["docker", "rm", "-f", name],),
                                  {"capture_output": True})
        give_up.start()
        for line in app.stdout:
            log.append(line.rstrip())
            step = re.search(r" Finger: \[\d+\] +\d+ mock (.*)", log[-1])
            problem = act(server, step.group(1)) if step else None
            if problem:
                problems.append(problem)
        code = app.wait()
        give_up.cancel()
    # What the app sent just before it ended may still be on its way to the list
    patience = time.monotonic() + 5
    while server.clients and time.monotonic() < patience:
        time.sleep(0.01)
    server.shutdown()
    server.server_close()

    if code != 0:
        problems.append(f"the app ended with exit code {code}" + (" (99: valgrind found an error)" if valgrind else ""))
    if not any(" Finger: done" in line for line in log):        # without this, no finger would look like no call
        problems.append("the script did not run to its end")
    calls = [f"{m.get('domain')}.{m.get('service')} {m.get('target', {}).get('entity_id')}"
             for m in server.received if m.get("type") == "call_service"]
    if calls != case["calls"]:
        problems.append(f"service calls were {calls or 'none'}, expected {case['calls'] or 'none'}")
    return problems, log, time.monotonic() - started


def build(everything):
    """The build stage of the app's image if asked for, and always the test build on top of it."""
    for cmd in ([["docker", "build", "-q", "--target", "build", "-t", BUILD_IMAGE, APP]] if everything else []) + \
            [["docker", "build", "-q", "-t", IMAGE, TOUCH]]:
        done = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
        if done.returncode != 0:
            raise Invalid(f"{done.stdout.rstrip()}\nthe test build failed: {' '.join(cmd)}")


def main():
    parser = argparse.ArgumentParser(description="Test what a touch does with a scripted finger")
    parser.add_argument("--no-build", action="store_true", help=f"take {BUILD_IMAGE} as it is")
    parser.add_argument("--image", help="run this image as it is instead of the test build; builds nothing")
    parser.add_argument("--valgrind", action="store_true", help="run under valgrind; without CASE those marked for it")
    parser.add_argument("--jobs", type=int, default=min(8, os.cpu_count() or 1), help="cases at the same time (%(default)s)")
    parser.add_argument("--out", metavar="DIR", help="an existing folder for the pictures of the operation `shot`")
    parser.add_argument("--verbose", action="store_true", help="show the app log also of the cases that pass")
    parser.add_argument("--list", action="store_true", help="only list the cases")
    parser.add_argument("case", nargs="*", help="part of the name of a case")
    args = parser.parse_args()
    sys.stdout.reconfigure(line_buffering=True)
    started = time.monotonic()
    try:
        cases = load_cases()
        chosen = [c for c in cases if any(part.lower() in c["name"].lower() for part in args.case)] if args.case else \
                 [c for c in cases if c.get("valgrind") or not args.valgrind or args.list]
        if not chosen:
            raise Invalid(f"no case with {' or '.join(args.case)} in its name")
        if args.list:
            for case in chosen:
                print(case["name"] + ("  [valgrind]" if case.get("valgrind") else ""))
            return 0
        if not args.image:
            build(not args.no_build)
    except Invalid as e:
        print(f"FAIL  {e}")
        return 1

    failed = 0
    with concurrent.futures.ThreadPoolExecutor(max(1, args.jobs)) as pool:
        runs = [pool.submit(run_case, case, i, args.image or IMAGE, args.valgrind, args.out) for i, case in enumerate(chosen)]
        for case, running in zip(chosen, runs):
            problems, log, seconds = running.result()
            failed += bool(problems)
            print(f"{'FAIL' if problems else 'PASS'}  {case['name']} ({seconds:.0f} s)")
            for line in problems + ([f"note: {case['note']}"] if problems and "note" in case else []):
                print(f"      {line}")
            if problems or args.verbose:
                print("\n".join(f"      | {line}" for line in log))
    print(f"{len(chosen) - failed} of {len(chosen)} cases passed in {time.monotonic() - started:.0f} s")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
