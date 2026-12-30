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

# Ids Home Assistant would refuse, one per rule; the app has to leave each of them out
INVALID = ["sensor.mock_bad_", "sensor._mock_bad", "_sensor.mock_bad", "sensor_.mock_bad", "sensor.mock__bad",
           "sensor.mock.bad", "sensor.", "Sensor.mock_bad", "sensor.mock bad"]
# Ids typed with white space around them, which have to work as the ids without it
PADDED = ["sensor.mock_place ", " \tsensor.mock_power\n", " button.mock_horn "]

LAYOUT = {
    "tabs": ["Test"],
    "widgets": [
        {"tab": "Test", "type": "weather", "entity": "weather.mock", "location": PADDED[0]},
        {"tab": "Test", "type": "gauge", "entity": "sensor.mock_level"},
        {"tab": "Test", "type": "value", "entity": PADDED[1]},
        {"tab": "Test", "type": "value", "entity": "sensor.mock_gone"},
        {"tab": "Test", "type": "energy"},
    ] + [{"tab": "Test", "type": "value", "entity": e} for e in INVALID],
    "footer": [{"entity": PRESS}, {"entity": PADDED[2]}],
}


def run_app(image, port, token, layout=LAYOUT):
    """One snapshot run against the mock; returns the exit code and the log."""
    name = f"ptdl-test-{os.getpid()}"
    with tempfile.TemporaryDirectory() as tmp:
        options = os.path.join(tmp, "options.json")
        with open(options, "w") as f:
            json.dump(layout, f)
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

    wanted = sorted({w[k].strip() for w in LAYOUT["widgets"] + LAYOUT["footer"] for k in ("entity", "location")
                     if k in w and w[k] not in INVALID})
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

    said = sorted(line for line in lines if "is not a valid entity id" in line)
    meant = sorted(f'Layout: "{e}" is not a valid entity id, ignored' for e in INVALID)
    problems = [] if said == meant else [f"lines about invalid ids were {said}, expected {meant}"]
    yield "invalid entity ids", problems


def check_device_widget(server, code, log):
    """The problems of a run with a widget for one device, which names one entity and reads twelve. Only the
    subscription: --states does not print the entities a widget finds by itself."""
    problems = [] if code == 0 else [f"the app ended with exit code {code}"]
    wanted = sorted([e for e in mock_ha.ENTITIES if ".mock_bank_" in e] + [PRESS])
    subscribed = [sorted(m.get("entity_ids", [])) for m in server.received if m.get("type") == "subscribe_entities"]
    if subscribed != [wanted]:
        problems.append(f"subscriptions were {subscribed}, expected one for {wanted}")
    return problems


def check_hold(server, code, log):
    """The problems of a run that presses a switch with a hold time, which has to act once. Others have a hold time
    that is not a number from 0 to 5, which has to be in the log."""
    problems = [] if code == 0 else [f"the app ended with exit code {code}"]
    calls = [(m.get("domain"), m.get("service"), m.get("target", {}).get("entity_id"))
             for m in server.received if m.get("type") == "call_service"]
    if calls != [("homeassistant", "toggle", PRESS)]:
        problems.append(f"service calls were {calls}, expected one homeassistant.toggle of {PRESS}")
    if not any(line[9:] == f"State: {PRESS} = {server.states[PRESS]}" for line in log.splitlines()):    # without the time
        problems.append(f"the app does not have the new state of {PRESS}, {server.states[PRESS]!r}")
    said = [line[9:] for line in log.splitlines() if "hold time" in line]
    meant = ["Options: the hold time of switch.mock_plain is not a number, the button acts on a tap",
             "Options: the hold time of switch.mock_foot is not a number, the button acts on a tap",
             "Options: the hold time of switch.mock_lamp is 9, outside 0 to 5, using 5",
             "Options: the hold time of switch.mock_dead is -1, outside 0 to 5, using 0"]
    if said != meant:
        problems.append(f"lines about unusable hold times were {said}, expected {meant}")
    return problems


def check_refusal(code, log):
    """The problems of a run in which the mock refuses the entity subscription."""
    problems = [] if code == 0 else [f"the app ended with exit code {code}"]
    meant = "Home Assistant: the entity subscription was refused, no values will arrive: the mock was told"
    if not any(line[9:].startswith(meant) for line in log.splitlines()):     # without the time
        problems.append(f"no log line starting {meant!r}")
    return problems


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
    results = list(check(server, code, log))

    bank = mock_ha.start()
    code, bank_log = run_app(args.image, bank.server_address[1], bank.token,
                             {"tabs": ["Test"], "widgets": [{"tab": "Test", "type": "aferiy_p280", "entity": "sensor.mock_bank_battery"}],
                              "footer": [{"entity": PRESS}]})
    bank.shutdown()
    results.append(("widget for one device", check_device_widget(bank, code, bank_log)))
    if results[-1][1]:
        log += "\nRun with the widget for one device:\n" + bank_log

    holding = mock_ha.start()
    code, hold_log = run_app(args.image, holding.server_address[1], holding.token,
                             {"tabs": ["Test"], "widgets": [{"tab": "Test", "type": "switch", "entity": PRESS, "hold": 1.5},
                                                          {"tab": "Test", "type": "switch", "entity": "switch.mock_plain", "hold": "1.5"}],
                              "footer": [{"entity": "switch.mock_foot", "hold": None}, {"entity": "switch.mock_lamp", "hold": 9},
                                         {"entity": "switch.mock_dead", "hold": -1}, {"entity": "switch.mock_pump"}]})
    holding.shutdown()
    results.append(("service call after a hold", check_hold(holding, code, hold_log)))
    if results[-1][1]:
        log += "\nRun with the hold time:\n" + hold_log

    refusing = mock_ha.start()
    refusing.refuse_subscription = True
    # nothing in this layout is wrong, only the server says no
    code, refused_log = run_app(args.image, refusing.server_address[1], refusing.token,
                                {"tabs": ["Test"], "widgets": [{"tab": "Test", "type": "value", "entity": "sensor.mock_power"}],
                                 "footer": [{"entity": PRESS}]})
    refusing.shutdown()
    results.append(("refused subscription", check_refusal(code, refused_log)))
    if results[-1][1]:
        log += "\nRun with the refused subscription:\n" + refused_log

    failed = False
    for name, problems in results:
        print(f"{'FAIL' if problems else 'PASS'}  {name}")
        for p in problems:
            print(f"      {p}")
        failed = failed or bool(problems)
    if failed or args.verbose:
        print("\nApp log:\n" + log)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
