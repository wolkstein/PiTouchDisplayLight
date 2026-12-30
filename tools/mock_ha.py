#!/usr/bin/env python3
"""Mock Home Assistant: the parts of the WebSocket API that Pi Touch Display Light uses.

For development and tests, standard library only. All entities and values are invented.

    python3 tools/mock_ha.py [--host 127.0.0.1] [--port 8123] [--token mock-token]

Point the app at it with PTDL_HA_HOST, PTDL_HA_PORT and SUPERVISOR_TOKEN (the token above).
"""
import argparse
import base64
import datetime
import hashlib
import json
import re
import socket
import socketserver
import struct
import threading

TOKEN = "mock-token"
TIME_ZONE = "Europe/Berlin"

# VALID_ENTITY_ID of homeassistant/core.py: one id that does not match gets the whole subscription refused
_PART = r"(?!_)[\da-z_]+(?<!_)"
VALID_ENTITY_ID = re.compile(r"^(?!.+__)" + _PART + r"\." + _PART + r"\Z")

ENTITIES = {
    "weather.mock": ("cloudy", {"friendly_name": "Mock weather", "temperature": 8, "humidity": 80,
                                "wind_speed": 12, "temperature_unit": "°C", "wind_speed_unit": "km/h"}),
    "sensor.mock_level": ("40", {"friendly_name": "Mock level", "unit_of_measurement": "%"}),
    "sensor.mock_power": ("120", {"friendly_name": "Mock power", "unit_of_measurement": "W"}),
    "sensor.mock_gone": ("1", {"friendly_name": "Mock entity that is removed"}),
    "sensor.mock_total": ("62.4", {"friendly_name": "Mock energy total", "unit_of_measurement": "kWh",
                                   "state_class": "total_increasing"}),
    "switch.mock_pump": ("off", {"friendly_name": "Mock pump"}),
    "switch.mock_plain": ("off", {"friendly_name": "Mock switch"}),
    "switch.mock_lamp": ("on", {"friendly_name": "Mock lamp"}),
    "switch.mock_foot": ("on", {"friendly_name": "Mock switch in the footer"}),
    "switch.mock_dead": ("unavailable", {"friendly_name": "Mock switch that is unavailable"}),
    "cover.mock_awning": ("closed", {"friendly_name": "Mock awning"}),
    "button.mock_horn": ("unknown", {"friendly_name": "Mock horn"}),
    "sensor.mock_place": ("Mockville", {"friendly_name": "Mock place name"}),
}

# A power bank as the aferiy_p280 widget expects it: twelve entities with the same beginning
ENTITIES.update({eid: (state, {"friendly_name": "Mock bank", **({"unit_of_measurement": unit} if unit else {})})
                 for eid, state, unit in (
    ("sensor.mock_bank_battery", "82", "%"),
    ("sensor.mock_bank_battery_s1", "64", "%"),
    ("sensor.mock_bank_battery_s2", "unknown", "%"),
    ("binary_sensor.mock_bank_connected_s1", "on", None),
    ("binary_sensor.mock_bank_connected_s2", "off", None),
    ("sensor.mock_bank_total_input_power", "1809", "W"),
    ("sensor.mock_bank_dc_input_power", "0", "W"),
    ("sensor.mock_bank_ac_input_power", "1001", "W"),
    ("sensor.mock_bank_output_power", "831", "W"),
    ("sensor.mock_bank_total_output_power", "808", "W"),
    ("sensor.mock_bank_remaining_minutes", "0", "min"),
    ("sensor.mock_bank_time_to_full_charge", "25", "min"))})

# Sent as differences right after the first full state: new states, and one removed entity.
CHANGES = {"sensor.mock_level": "73", "weather.mock": "rainy", "sensor.mock_bank_output_power": "845"}
REMOVED = ["sensor.mock_gone"]

ENERGY_PREFS = {"energy_sources": [
    {"type": "solar", "stat_energy_from": "sensor.mock_solar"},
    {"type": "grid", "stat_energy_from": "sensor.mock_grid_in", "stat_energy_to": "sensor.mock_grid_out"},
]}


class Mock(socketserver.ThreadingTCPServer):
    """The server. It records what clients sent, so a test can look at it afterwards."""

    allow_reuse_address = True
    daemon_threads = True

    def __init__(self, address, token=TOKEN, verbose=False):
        super().__init__(address, Client)
        self.token = token
        self.verbose = verbose
        self.states = {eid: state for eid, (state, _) in ENTITIES.items()}
        self.removed = set()
        self.authenticated = False
        self.received = []          # every command after the login, in order
        self.clients = []           # the connections that are open
        self.refuse_subscription = False    # for tests: refuse it whatever it holds
        self.ignore_calls = False   # for tests: accept a service call, but let nothing happen

    def change(self, eid, state=None, attributes=None):
        """For tests: an entity changes by itself, not through a service call."""
        if state is not None:
            self.states[eid] = state
        new = {**({"s": state} if state is not None else {}), **({"a": attributes} if attributes else {})}
        for client in list(self.clients):
            if eid in client.watched:
                client.event(client.entity_sub, {"c": {eid: {"+": new}}})

    def drop_clients(self):
        """For tests: the connection breaks without a goodbye."""
        for client in list(self.clients):
            client.connection.shutdown(socket.SHUT_RDWR)


class Client(socketserver.StreamRequestHandler):
    def log(self, text):
        if self.server.verbose:
            print(text, flush=True)

    def handshake(self):
        headers = {}
        self.rfile.readline()
        while True:
            line = self.rfile.readline().decode("latin-1").strip()
            if not line:
                break
            name, _, value = line.partition(":")
            headers[name.lower()] = value.strip()
        key = headers.get("sec-websocket-key")
        if not key:
            return False
        accept = base64.b64encode(hashlib.sha1((key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest())
        self.wfile.write(b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                         b"Sec-WebSocket-Accept: " + accept + b"\r\n\r\n")
        return True

    def send_frame(self, opcode, data):
        n = len(data)
        if n < 126:
            head = struct.pack("!BB", 0x80 | opcode, n)
        elif n < 65536:
            head = struct.pack("!BBH", 0x80 | opcode, 126, n)
        else:
            head = struct.pack("!BBQ", 0x80 | opcode, 127, n)
        self.wfile.write(head + data)

    def send(self, message):
        self.send_frame(1, json.dumps(message).encode())

    def read(self, n):
        data = self.rfile.read(n)
        if len(data) != n:
            raise ConnectionError("closed")
        return data

    def receive(self):
        """The next text message, or None when the client closes. The app never fragments."""
        while True:
            first, second = self.read(2)
            opcode, n = first & 0x0F, second & 0x7F
            if n == 126:
                n = struct.unpack("!H", self.read(2))[0]
            elif n == 127:
                n = struct.unpack("!Q", self.read(8))[0]
            mask = self.read(4) if second & 0x80 else bytes(4)
            data = bytes(b ^ mask[i & 3] for i, b in enumerate(self.read(n)))
            if opcode == 8:
                return None
            if opcode == 9:
                self.send_frame(10, data)
            elif opcode == 1:
                return json.loads(data)

    def result(self, msg, result=None):
        self.send({"id": msg["id"], "type": "result", "success": True, "result": result})

    def event(self, sub, event):
        self.send({"id": sub, "type": "event", "event": event})

    def handle(self):
        self.entity_sub, self.watched = None, []
        self.server.clients.append(self)
        try:
            if not self.handshake():
                return
            self.log("client connected")
            self.send({"type": "auth_required", "ha_version": "mock"})
            auth = self.receive()
            if not auth or auth.get("type") != "auth" or auth.get("access_token") != self.server.token:
                self.log("login refused")
                self.send({"type": "auth_invalid", "message": "wrong token"})
                return
            self.server.authenticated = True
            self.send({"type": "auth_ok", "ha_version": "mock"})
            while (msg := self.receive()) is not None:
                self.log("received " + json.dumps(msg))
                self.server.received.append(msg)
                self.command(msg)
        except (ConnectionError, OSError):
            pass
        finally:
            self.server.clients.remove(self)
        self.log("client gone")

    def command(self, msg):
        kind, states = msg.get("type"), self.server.states
        if kind == "ping":
            self.send({"id": msg["id"], "type": "pong"})
        elif kind == "get_config":
            self.result(msg, {"time_zone": TIME_ZONE})
        elif kind == "subscribe_entities":
            ids = msg.get("entity_ids", [])
            bad = [e for e in ids if not VALID_ENTITY_ID.match(e)]
            if bad or self.server.refuse_subscription:
                text = (f"Entity ID {bad[0]} is an invalid entity ID at 'entity_ids'. Got {ids}" if bad
                        else "the mock was told to refuse the subscription")
                self.send({"id": msg["id"], "type": "result", "success": False,
                           "error": {"code": "invalid_format", "message": text}})
                return
            self.entity_sub = msg["id"]
            self.watched = [e for e in msg.get("entity_ids", []) if e in states and e not in self.server.removed]
            self.result(msg)
            self.event(msg["id"], {"a": {e: {"s": states[e], "a": ENTITIES[e][1]} for e in self.watched}})
            changed = {e: s for e, s in CHANGES.items() if e in self.watched}
            removed = [e for e in REMOVED if e in self.watched]
            states.update(changed)
            self.server.removed.update(removed)
            if changed:
                self.event(msg["id"], {"c": {e: {"+": {"s": s}} for e, s in changed.items()}})
            if removed:
                self.event(msg["id"], {"r": removed})
        elif kind == "weather/subscribe_forecast":
            self.result(msg)
            daily = msg.get("forecast_type") == "daily"
            now = datetime.datetime.now(datetime.timezone.utc).replace(minute=0, second=0, microsecond=0)
            step = datetime.timedelta(days=1) if daily else datetime.timedelta(hours=1)
            forecast = [{"datetime": (now + i * step).isoformat(), "condition": "sunny", "temperature": 9 + i,
                         **({"templow": 3 + i} if daily else {})} for i in range(1, 7)]
            self.event(msg["id"], {"type": msg.get("forecast_type"), "forecast": forecast})
        elif kind == "energy/get_prefs":
            self.result(msg, ENERGY_PREFS)
        elif kind == "recorder/statistics_during_period":
            today = datetime.datetime.now().astimezone().replace(hour=0, minute=0, second=0, microsecond=0)
            start = int(today.timestamp() * 1000)
            self.result(msg, {s: [{"start": start, "change": 1.5}] for s in msg.get("statistic_ids", [])})
        elif kind == "get_states":
            self.result(msg, [{"entity_id": e, "state": s, "attributes": ENTITIES[e][1]}
                              for e, s in states.items() if e not in self.server.removed])
        elif kind == "call_service":
            self.result(msg, {})
            self.call_service(msg)
        else:
            self.send({"id": msg.get("id"), "type": "result", "success": False,
                       "error": {"code": "unknown_command", "message": "the mock does not know " + str(kind)}})

    def call_service(self, msg):
        """Switches and covers follow the call and report the new state; buttons have nothing to report."""
        eid = msg.get("target", {}).get("entity_id") or ""
        on, off = {"switch": ("on", "off"), "cover": ("open", "closed")}.get(eid.split(".")[0], (None, None))
        if not on or eid not in self.server.states or self.server.ignore_calls:
            return
        new = {"toggle": off if self.server.states[eid] == on else on, "turn_on": on, "turn_off": off}.get(msg.get("service"))
        if new:
            self.server.states[eid] = new
            if eid in self.watched:
                self.event(self.entity_sub, {"c": {eid: {"+": {"s": new}}}})


def start(token=TOKEN):
    """Runs a mock on a free local port in the background (for tests)."""
    server = Mock(("127.0.0.1", 0), token)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server


def main():
    parser = argparse.ArgumentParser(description="Mock Home Assistant WebSocket server")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8123)
    parser.add_argument("--token", default=TOKEN)
    args = parser.parse_args()
    with Mock((args.host, args.port), args.token, verbose=True) as server:
        print(f"Mock Home Assistant on {args.host}:{args.port}, token {args.token}, entities: {', '.join(ENTITIES)}", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
