---
id: T-0043
title: Describe how to get a place name for the weather widget from OpenStreetMap
type: docs
state: draft
tier: small
created: 2026-12-29
updated: 2026-12-29
depends: []
context: [docs/PROJECT.md, docs/development/builder.md, README.md, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md]
commits: []
---

## Goal

A user who wants a place name in the weather widget should find in the documentation how to get one in Home Assistant, with OpenStreetMap's geocoder Nominatim, without an account or token. Decision of the maintainer, 29 December 2026; it follows T-0040, which left the service unnamed.

## Context

- The app itself stays as it is and contacts nothing for this (D-016). The sensor lives in Home Assistant, and Home Assistant sends the position to the service.
- Facts read on 29 December 2026:
  - Nominatim reverse: `https://nominatim.openstreetmap.org/reverse?lat=..&lon=..`, `format=jsonv2`, `zoom` 10 is city level, 12 town, 13 village. The answer has `name` and an `address` object whose keys depend on the place (`city`, `town`, `village`, ...).
  - Usage policy (operations.osmfoundation.org/policies/nominatim/): at most 1 request per second; a User-Agent or Referer that identifies the application; results must be cached, and "clients sending repeatedly the same query may be classified as faulty and blocked"; "periodic requests from apps are considered bulk geocoding and as such are strongly discouraged. It may be okay if your app has very few users and applies appropriate caching of results"; the service can be withdrawn at any time.
  - Home Assistant's `rest:` integration has `resource_template`, `headers`, `scan_interval` and a `sensor:` list with `value_template` and `value_json`.
- Ruled out on 29 December 2026: taking the name from the weather data. The maintainer listed the attributes of the weather entity of Home Assistant's default weather service (met.no): measurements, units, supported features, attribution and the entity's display name. No place name is among them.
- What follows for the hint: ask only when the position has moved, not on a timer; round the position to two decimals (about a kilometre, as D-017 does); name the policy and link it.
- Rate wanted by the maintainer (29 December 2026): every 15 minutes while the position changes. The first candidate asked at every change of the rounded position, which on a motorway is more than once a minute; the automation below asks when the rounded position has been the same for two minutes (arrived, or slow), and every 15 minutes while it has changed within the last 15. No request on a timer while parked: the answer would be the same, and the policy warns against repeating the same query. The `rest:` sensor's own daily poll remains.
- Noise (maintainer, 29 December 2026): the GNSS position wanders around a parked vehicle, at times by 50 m. A merely rounded position flips between two values when the vehicle stands near a rounding boundary, and every flip would cause a request. The candidate therefore keeps an anchor that moves only when the position is more than 0.5 km away from it (the unit of `distance()` follows Home Assistant's unit system; 0.5 assumes kilometres); the request uses the anchor rounded to two decimals.
- Tried on 29 December 2026 in the maintainer's Home Assistant (2026.12.3, metric units): the configuration below passed `ha core check`, and after a restart `sensor.position_anchor` held the position with three decimals and `sensor.place_name` held the name of the town. `zoom=10` gave the town's name there; the countryside has not been tried. Not yet seen: the automation firing after a move, and the name in the widget.
- Seen on that try: right after the restart Home Assistant's own location had longitude 0 for a moment, because an automation of that installation sets the location while one of its two source sensors has no value yet. The anchor followed and corrected itself a minute later. The two-minute wait of the automation keeps such a jump from causing a request, and the documentation should say that whatever feeds Home Assistant's location must not write half a position.
- The configuration as tried, under an existing `template:` key the first block is one more list item:

```yaml
template:
  - triggers:
      - trigger: state
        entity_id: zone.home
      - trigger: homeassistant
        event: start
    sensor:
      - name: "Position anchor"
        icon: mdi:anchor
        state: >-
          {% set lat = state_attr('zone.home', 'latitude') %}
          {% set lon = state_attr('zone.home', 'longitude') %}
          {% set cur = this.state | default('') %}
          {% set old = cur.split(',') %}
          {% if lat is none or lon is none %}{{ cur }}
          {% elif old | length == 2 and distance(lat, lon, old[0] | float(0), old[1] | float(0)) < 0.5 %}{{ cur }}
          {% else %}{{ lat | round(3) }},{{ lon | round(3) }}{% endif %}

rest:
  - resource_template: >-
      {% set a = states('sensor.position_anchor').split(',') %}
      {% set lat = a[0] if a | length == 2 else state_attr('zone.home', 'latitude') %}
      {% set lon = a[1] if a | length == 2 else state_attr('zone.home', 'longitude') %}
      https://nominatim.openstreetmap.org/reverse?format=jsonv2&zoom=10&lat={{ lat | float(0) | round(2) }}&lon={{ lon | float(0) | round(2) }}
    headers:
      User-Agent: "HomeAssistant-place-name-sensor/1.0 (private installation)"
    scan_interval: 86400
    timeout: 20
    sensor:
      - name: "Place name"
        icon: mdi:map-marker
        value_template: >-
          {{ value_json.name or value_json.address.city | default(value_json.address.town | default(value_json.address.village | default(''))) }}

automation:
  - alias: "Place name follows the position"
    triggers:
      - trigger: state
        entity_id: sensor.position_anchor
        for: "00:02:00"
      - trigger: time_pattern
        minutes: "/15"
    conditions:
      - condition: template
        value_template: "{{ trigger.platform == 'state' or (now() - states.sensor.position_anchor.last_changed) < timedelta(minutes=15) }}"
    actions:
      - action: homeassistant.update_entity
        target:
          entity_id: sensor.place_name
```

## Scope

Not ready to build: waits for the maintainer's try of the candidate. Then: a part "A place name for the weather widget" in `DOCS.md` with the configuration that worked, the two rules above and the link to the policy; one line in `README.md` that points to it; a changelog line. Not in scope: any change to the app.

## Acceptance criteria

- [ ] The configuration in the documentation was tried in a Home Assistant and gave a place name
- [ ] `DOCS.md` names the usage policy, links it and says that the position leaves Home Assistant
- [ ] `README.md` points to that part

## Verification

_To be filled in after the work._

## Log

- 2026-12-29 wolkstein: Maintainer: the weather entity carries no place name in its attributes, so the name cannot come with the weather. It stays with a sensor fed by OpenStreetMap; waits for the maintainer's try of the candidate configuration
- 2026-12-29 wolkstein: The configuration was tried in the maintainer's Home Assistant and gave a place name, see Context. Still open before the documentation is written: the name in the weather widget, and the automation after a move
- 2026-12-29 wolkstein: Device, 29 December 2026: the weather widget shows the name from the sensor. Still not seen: the automation after a move

## Result
