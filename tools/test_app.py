#!/usr/bin/env python3
"""Runs the app in its container against the mock Home Assistant and reports pass or fail.

    python3 tools/test_app.py [--no-build] [--image NAME] [--verbose]

Needs Docker on Linux (the container uses the host network). Standard library only.
"""
import argparse
import json
import os
import re
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True      # leave no __pycache__ in the repository
import mock_ha  # noqa: E402

APP = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pi_touch_display_light")
PRESS = "switch.mock_pump"

LAYOUT = {
    "tabs": ["Test"],
    "widgets": [
        {"tab": "Test", "type": "weather", "entity": "weather.mock"},
        {"tab": "Test", "type": "gauge", "entity": "sensor.mock_level"},
        {"tab": "Test", "type": "value", "entity": "sensor.mock_power"},
        {"tab": "Test", "type": "value", "entity": "sensor.mock_gone"},
        {"tab": "Test", "type": "energy"},
    ],
    "footer": [{"entity": PRESS}, {"entity": "button.mock_horn"}],
}


def run_app(image, port, token):
    """One snapshot run against the mock; returns the exit code and the log."""
    name = f"ptdl-test-{os.getpid()}"
    with tempfile.TemporaryDirectory() as tmp:
        options = os.path.join(tmp, "options.json")
        with open(options, "w") as f:
            json.dump(LAYOUT, f)
        cmd = ["docker", "run", "--rm", "--name", name, "--network", "host",
               "-e", "PTDL_HA_HOST=127.0.0.1", "-e", f"PTDL_HA_PORT={port}", "-e", f"SUPERVISOR_TOKEN={token}",
               "-v", f"{options}:/options.json:ro", image,
               "pi-touch-display-light", "--snapshot", "/tmp/panel.png", "--options", "/options.json",
               "--press", PRESS, "--states"]
        try:
            run = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
        except subprocess.TimeoutExpired:
            subprocess.run(["docker", "rm", "-f", name], capture_output=True)
            return None, "the app did not finish within 60 s"
    return run.returncode, run.stdout + run.stderr


def check(server, code, log):
    """Yields (name, list of problems) for each thing under test."""
    lines = [re.sub(r"^\d\d:\d\d:\d\d ", "", line) for line in log.splitlines()]     # without the time
    commands = server.received
    of_type = lambda kind: [m for m in commands if m.get("type") == kind]

    wanted = sorted([w["entity"] for w in LAYOUT["widgets"] if "entity" in w] + [f["entity"] for f in LAYOUT["footer"]])
    subscribed = [sorted(m.get("entity_ids", [])) for m in of_type("subscribe_entities")]
    problems = []
    if code != 0:
        problems.append(f"the app ended with exit code {code}")
    if not server.authenticated:
        problems.append("the mock saw no successful login")
    if subscribed != [wanted]:
        problems.append(f"subscriptions were {subscribed}, expected one for {wanted}")
    if not any(line.startswith("Home Assistant: connected") for line in lines):
        problems.append("the app did not log that it connected")
    problems += [line for line in lines if "request" in line and "failed" in line]
    yield "connection", problems

    got = dict(line[len("State: "):].split(" = ", 1) for line in lines if line.startswith("State: "))
    expected = {e: server.states[e] for e in wanted if e not in server.removed}
    problems = [f"{e}: app has {got.get(e)!r}, mock has {expected.get(e)!r}"
                for e in sorted(set(got) | set(expected)) if got.get(e) != expected.get(e)]
    if not set(mock_ha.REMOVED) <= server.removed:
        problems.append("the mock never sent its removal")
    yield "entity updates", problems

    calls = [(m.get("domain"), m.get("service"), m.get("target", {}).get("entity_id")) for m in of_type("call_service")]
    problems = []
    if calls != [("homeassistant", "toggle", PRESS)]:
        problems.append(f"service calls were {calls}, expected one homeassistant.toggle of {PRESS}")
    before = mock_ha.ENTITIES[PRESS][0]
    if got.get(PRESS) in (None, before):
        problems.append(f"{PRESS} is still {got.get(PRESS)!r} in the app after the press")
    yield "service call", problems

    problems = []
    kinds = sorted(m.get("forecast_type", "") for m in of_type("weather/subscribe_forecast"))
    if kinds != ["daily", "hourly"]:
        problems.append(f"forecast subscriptions were {kinds}, expected daily and hourly")
    if not of_type("energy/get_prefs") or not of_type("recorder/statistics_during_period"):
        problems.append("the app did not ask for the energy sources and their statistics")
    yield "forecast and energy requests", problems


def main():
    parser = argparse.ArgumentParser(description="Test the app against the mock Home Assistant")
    parser.add_argument("--image", default="pi-touch-display-light:dev")
    parser.add_argument("--no-build", action="store_true", help="use the image as it is")
    parser.add_argument("--verbose", action="store_true", help="show the app log also when everything passes")
    args = parser.parse_args()

    if not args.no_build and subprocess.run(["docker", "build", "-q", "-t", args.image, APP]).returncode != 0:
        print("FAIL  build")
        return 1

    server = mock_ha.start()
    code, log = run_app(args.image, server.server_address[1], server.token)
    server.shutdown()

    failed = False
    for name, problems in check(server, code, log):
        print(f"{'FAIL' if problems else 'PASS'}  {name}")
        for p in problems:
            print(f"      {p}")
        failed = failed or bool(problems)
    if failed or args.verbose:
        print("\nApp log:\n" + log)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
