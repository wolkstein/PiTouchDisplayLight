---
id: T-0043
title: Describe how to get a place name for the weather widget from OpenStreetMap
type: docs
state: done
tier: small
created: 2026-12-29
updated: 2027-01-01
depends: []
context: [docs/PROJECT.md, docs/development/builder.md, README.md, pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md]
commits: [26560cd]
functional_test: confirmed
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

Text only, four places. No change to the app. Copy the texts as they stand here.

1. `pi_touch_display_light/DOCS.md`: insert the following section directly before the heading `## Places nearby`, with one empty line before and after it. Everything between the two marker lines, without the marker lines:

<<<SECTION
## A place name for the weather widget

The weather widgets show a place name when `location` names an entity whose state is that name.
Home Assistant knows where it is, but only as coordinates, and the app does not send the position
anywhere. The name therefore has to be made in Home Assistant. One way that needs no account and
no key is Nominatim, the geocoder of OpenStreetMap. The configuration below was tried with Home
Assistant 2026.12; it goes into `configuration.yaml`, and the last block is an automation.

Before you use it, read the
[Nominatim usage policy](https://operations.osmfoundation.org/policies/nominatim/). In short: at
most one request per second, a `User-Agent` that says who is asking, no requests on a timer, and
never the same request again and again. The service is run by the OpenStreetMap Foundation for
free and can be withdrawn at any time. The configuration keeps to this:

- The position leaves Home Assistant rounded to two decimals, which is about a kilometre.
- `sensor.position_anchor` moves only when the position is more than 500 m away from it (0.5 in
  the template, in the length unit of your Home Assistant), so the noise of a GNSS receiver
  around a parked vehicle causes no request.
- The automation asks when the anchor has not moved for two minutes, and every 15 minutes while
  it is moving. While you stay, nothing is asked except once a day.
- Put a contact into the `User-Agent` line.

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

Then enter `sensor.place_name` as `location` of the weather widget. Whatever keeps the location of
Home Assistant up to date must write latitude and longitude together: half a position, for
example a longitude of 0 while a sensor has no value yet, moves the anchor to a place you are not
at.
SECTION>>>

2. `pi_touch_display_light/DOCS.md`, the list item that begins with "`location` (weather widgets):": add at its end, as a new sentence in the same item, `See "A place name for the weather widget" below.` Keep the two-space indent of the item's continuation lines and lines of at most 100 characters.

3. `README.md`: directly after the line that begins with "The layout is set up in the editor or in the app configuration", add an empty line and this paragraph:

   ```
   The weather widgets can show the name of the place you are at. The app does not look it up itself;
   [DOCS.md](pi_touch_display_light/DOCS.md) describes how Home Assistant gets it from OpenStreetMap.
   ```

4. `pi_touch_display_light/CHANGELOG.md`: add one line at the end of the list under `## 0.5.5`: "The documentation describes how to get a place name for the weather widget from OpenStreetMap in Home Assistant." Do not bump the version: 0.5.5 is not published yet (decision of the planner).

Not in scope: any change to C code, to the editor or to the configuration text itself.

## Acceptance criteria

- [x] The configuration in the documentation was tried in a Home Assistant and gave a place name
- [x] `DOCS.md` has the section, names the usage policy, links it and says that the position leaves Home Assistant
- [x] The `location` item points to the section
- [x] `README.md` points to `DOCS.md` for it
- [x] Changelog line under 0.5.5; version unchanged
- [x] `python3 tools/check.py` passes

## Verification

- The four texts were inserted by a script that copied the text between the `<<<SECTION` and `SECTION>>>` markers of this ticket verbatim, so the section is exactly the Scope text (the marker lines are not in DOCS.md). The script is not in the repository.
- `git diff --stat`: README.md, pi_touch_display_light/CHANGELOG.md, pi_touch_display_light/DOCS.md only. Section starts at DOCS.md line 132, before `## Places nearby`. The `location` item ends with the new sentence. CHANGELOG 0.5.5 has one new line; `config.yaml` and `ptdl.h` untouched.
- `python3 tools/tickets.py check`: 45 ticket(s), 5 session(s), 0 problem(s).
- `python3 tools/check.py`: see the result line below.
- Changed after the review: the first paragraph of the section, on the reviewer's finding about duplicate keys. It now says to add entries under an existing `template:`, `rest:` or `automation:` key, and that the automation can be made in the automation editor. Nothing else changed. `python3 tools/check.py` was run again after this change.
- Not verified: that the configuration works for another place (only the town was tried, `zoom=10`; the countryside not), the automation firing after a move, and the name in the widget on the device. The Nominatim usage policy text was taken from the ticket Context, not re-read in this build.

## Functional test

- [x] After the vehicle has moved more than 500 m and stood for two minutes, the weather widget shows the name of the new place

## Log

- 2026-12-29 wolkstein: Maintainer: the weather entity carries no place name in its attributes, so the name cannot come with the weather. It stays with a sensor fed by OpenStreetMap; waits for the maintainer's try of the candidate configuration
- 2026-12-29 wolkstein: The configuration was tried in the maintainer's Home Assistant and gave a place name, see Context. Still open before the documentation is written: the name in the weather widget, and the automation after a move
- 2026-12-29 wolkstein: Device, 29 December 2026: the weather widget shows the name from the sensor. Still not seen: the automation after a move
- 2026-12-29 wolkstein: Maintainer, 29 December 2026: build it. The automation after a move has still not been seen; that becomes a functional test
- 2026-12-29 wolkstein: draft -> ready. The configuration was tried and the name shows in the widget; scope written out as text to copy
- 2026-12-29 wolkstein: ready -> in_progress. Branch ticket/T-0043
- 2026-12-29 ticket-builder-small: in_progress -> review. Docs: place name via OpenStreetMap section in DOCS.md, location item link, README paragraph, changelog line
- 2026-12-29 ticket-builder-small: functional test none -> pending
- 2026-12-29 planner-fable: review -> in_progress. Review finding: the section tells the reader to put all three blocks into configuration.yaml. A file that already has a template:, rest: or automation: key (the usual 'automation: !include automations.yaml') would then hold the key twice. The sentence has to say so; the builder gets the exact wording
- 2026-12-29 ticket-builder-small: in_progress -> review. Rework: first paragraph of the section on duplicate keys
- 2026-12-29 ticket-builder-small: functional test pending -> pending
- 2026-12-29 wolkstein: finished ticket/T-0043 at f6cb7518ec57049a50d8dd36a87e802932f2d6f6
- 2026-12-29 planner-fable: review -> done. Reviewed by the planner, see Result
- 2027-01-01 maintainer: functional test, ticked item(s) 1. Not a drive: the location of Home Assistant was set to a city centre for a test; about two minutes later the weather widget showed that city's name
- 2027-01-01 maintainer: functional test pending -> confirmed

## Result

`DOCS.md` has the section "A place name for the weather widget" with a configuration for Home Assistant that asks OpenStreetMap's Nominatim, and the rules of that service; the `location` item and `README.md` point to it. Part of version 0.5.5. The app is unchanged.

Review by the planner: the diff was read and holds only the texts of the Scope, no entity names, places or coordinates of the maintainer's installation. One finding went back to the builder: the text told the reader to write keys into `configuration.yaml` that the file usually has already; the sentence was corrected. `python3 tools/check.py` was run by the builder after the rework, not again by the planner (text only).

Tried: the configuration in the maintainer's Home Assistant, in a town, with the name showing in the widget. Not tried: the automation after a move (functional test), the countryside, and the configuration exactly as printed, since the maintainer's automation lives in `automations.yaml` in that file's own style.
