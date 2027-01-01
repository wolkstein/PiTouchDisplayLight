# Pi Touch Display Light

Draws a touch panel straight onto the display attached to the Home Assistant host. The panel
consists of tabs filled with widgets and an optional footer with buttons that stays visible on
every tab.

## Editor

Open the app's web interface ("Touch Panel" in the sidebar, or "Open web UI" on the app page) to
edit the layout. The editor offers the entities that exist in Home Assistant while you type,
filtered by what the widget can show, and takes the label from the entity's name. "Save and show"
stores the layout and rebuilds the panel at once, without restarting the app.

Only the `energy` and `places` widgets can do without an entity; every other widget and every footer
button needs one. The editor marks an entity field that is still empty, and when saving it says how
many widgets and buttons it left out for that reason.

The layout can also be written as YAML in the app configuration, as described below. That
configuration is the starting point: as soon as a layout has been saved in the editor, the
editor's layout is used and the `language`, `tabs`, `widgets`, `footer`, `footer_columns` and
`screen_off_minutes` options are ignored.

## Example

```yaml
language: en
tabs:
  - Weather
  - Power
widgets:
  - tab: Weather
    type: weather
    entity: weather.forecast_home
  - tab: Power
    type: gauge
    entity: sensor.battery_level
    name: Battery
    unit: "%"
    min: 0
    max: 100
    zones: "0:red, 20:yellow, 40:green"
  - tab: Power
    type: bar
    entity: sensor.input_power
    name: Input
    max: 1800
    size: full
    color: green
  - tab: Power
    type: switch
    entity: switch.inverter
    name: Inverter
    color: orange
footer:
  - entity: switch.usb_output
    name: USB
    color: blue
```

## Options

| Option | Meaning |
|---|---|
| `language` | `en` or `de`: weekdays, weather conditions, decimal separator. |
| `tabs` | Tab titles in display order. With a single tab the tab bar is hidden. |
| `widgets` | The widgets, in display order within their tab. |
| `footer` | Up to 24 buttons that stay visible below the tabs. |
| `footer_columns` | Buttons per footer row, 1 to 6. The footer grows upwards row by row: 12 buttons in 3 columns give a 3x4 grid. |
| `screen_off_minutes` | Switches the display off after this many minutes without a touch; a touch switches it on again and does nothing else. 0 = always on. |
| `drm_device` | DRM card, e.g. `/dev/dri/card1`. Empty = first card with a connected display. |
| `touch_device` | Input device, e.g. `/dev/input/event5`. Empty = first touch device. |
| `hardware_test` | Shows the test screen (colour bars, touch corners) instead of the panel. |
| `places_server` | Optional: URL of an Overpass API server for the `places` widget, instead of the built-in public ones. |

## Reading the log

Every line the app writes starts with the local time (`HH:MM:SS`); the first line of a start also
names the date and the time zone. Lines written before Home Assistant has told the app its time
zone may be in another zone than later ones. Messages of the graphics library, and the last words
of a crash or a forced exit, carry no time. Without network time after a power cycle the clock,
and with it these times, can be wrong.

The app log begins anew with every start. To show what happened before, the app keeps a short
record in its data folder and prints it under `Earlier runs:`, oldest first, about 20 lines:

```
16:43:10 Earlier runs:
16:43:10   2026-12-28 16:05:02 CET start 0.5.4
16:43:10   2026-12-28 16:30:11 CET stop signal 15 after 1509 s
16:43:10   2026-12-28 16:31:40 CET start 0.5.4
```

- `start`: the app started, with its version.
- `stop signal N after S s`: the app was asked to stop (15 is the usual stop or restart) and ended
  in order after running for S seconds.
- A `start` with no `stop` line after it: that run did not end in order, for example because the
  power was cut, the process was killed or crashed, it could not set up the display, or it had to
  force its own exit.
- `log output lost`: the app could not write its log any more, but kept running.

## When something does not work

Start with the app log (the "Log" tab of the app page).

### No display found

The log says `ERROR: no DRM card with a connected display found`, and the app ends. The lines under
`Devices in the container:` before it list the cards in `/dev/dri` that the app can see.

Without the app running, the display should show the boot messages and the console of Home Assistant.
If it stays dark even then, the cause is below the app: switch the power off, check the display's
cable and connector (see "Installation" in the
[README](https://github.com/wolkstein/PiTouchDisplayLight#installation)), and start again. Then start
the app. If the option `drm_device` is set, clear it.

### A picture but no touch

The log says `WARNING: no touch device found, display runs without input`. In the one case seen, the
touch controller of the Raspberry Pi Touch Display 2 did not answer when the system started. The
kernel log of the host then holds a line like this:

```
Goodix-TS 11-005d: probe with driver Goodix-TS failed with error -121
```

`ha host logs --identifier kernel`, in a terminal with access to the Home Assistant command line,
shows the kernel log. Restart the whole system (reboot the host, or switch the power off and on).
Restarting the app, or only Home Assistant, does not help: the kernel does not try again. The app
looks for the touch device only when it starts.

### The app is stopped, its log has no closing line

The app is found stopped although its watchdog is switched on, and its log does not say why. This
was seen on one device, a Raspberry Pi 5 with 1 GB of RAM running Home Assistant OS 18.5.

The signs:

- The app log ends with an `Alive:` line or any other ordinary one. There is no `Stopped by signal`.
- After the next start, the record under `Earlier runs:` (see "Reading the log") shows a `start` line
  for that run with no `stop` line after it.
- The Supervisor log says `App Pi Touch Display Light exited with non-zero exit code 137`.
- The kernel log of the host (`ha host logs --identifier kernel`) has lines
  `Out of memory: Killed process ...` at that time.

What happened: the kernel of the host killed several processes at once (its out-of-memory killer),
among them the first process of the app's container. The app cannot catch this kind of kill, so it
writes no closing line. The app's own memory was small and steady (10.9 MB); it was not the cause.
Why the kernel killed processes there is not known yet.

The watchdog reacts at once (`Watchdog found app Pi Touch Display Light is failed, restarting...`)
and normally has the app back within a minute. But the same burst of kills can end the Supervisor
as well. When that happens after the watchdog has removed the old container and before it has started
the new one, the Supervisor that comes back (`Detected Supervisor restart`) finds nothing to restart,
and the app stays stopped. This was so in two of five bursts.

An automation in Home Assistant can start the app again. It does not remove the cause.

1. Enable the sensor that says whether the app runs. It belongs to the integration "Home Assistant
   Supervisor" and is disabled by default: Settings > Devices & services > Home Assistant Supervisor
   > the device "Pi Touch Display Light" > the disabled entities. In an English Home Assistant it is
   called "Running" and its id is `binary_sensor.pi_touch_display_light_running`. In another
   language the id differs: take the id shown there.
2. Create a new automation, switch its editor to YAML and paste this. Put your sensor's id in all
   places if it differs.

   ```yaml
   alias: Start the touch panel when it is not running
   mode: single
   triggers:
     - trigger: state
       entity_id: binary_sensor.pi_touch_display_light_running
       to: "off"
       for: "00:02:00"
     - trigger: homeassistant
       event: start
     - trigger: time_pattern
       minutes: "/10"
   conditions:
     - condition: state
       entity_id: binary_sensor.pi_touch_display_light_running
       state: "off"
   actions:
     - action: hassio.addon_start
       data:
         addon: 75012f75_pi_touch_display_light
   ```

3. Check the value of `addon`. It is the app's slug: the "Hostname" shown on the app's page, with
   underscores in place of the dashes. `75012f75_pi_touch_display_light` is the one for this
   repository; a fork has another one.
4. Save the automation.

The two minutes leave the watchdog its turn. The trigger every ten minutes is there in case the
sensor misses a change while the Supervisor restarts. The sensor is refreshed only every few
minutes, so the panel can be away for some minutes.

An app you stop on purpose is started again within ten minutes: switch the automation off first.

## Widgets

Every widget needs `tab` and `type`, and all but `energy` need `entity`. `size` sets the width:
`full`, `half` (default), `third` or `quarter` of the display. Widgets fill the tab from left to
right, top to bottom.

| Type | Shows | Options |
|---|---|---|
| `weather` | Current weather, clock, hourly and daily forecast of a `weather` entity. Always full width. | |
| `weather_compact` | One row with current weather, clock and the next three hours. Always full width. | |
| `energy` | Energy in kWh for today, the last 7 days and the current month, plus a chart of the last 7 days. Always full width, needs no entity. | |
| `gauge` | Round gauge with needle. | `name`, `unit`, `min`, `max`, `decimals`, `zones`, `color` |
| `bar` | Horizontal bar. | `name`, `unit`, `min`, `max`, `decimals`, `zones`, `color` |
| `value` | A number or a text state. | `name`, `unit`, `decimals` |
| `trip` | Trip meter: what a total, such as an energy meter in kWh, has gained since it was started. Start, pause and resume like a stopwatch; hold "Zero" to reset. | `name`, `unit`, `decimals`, `price`, `currency`, `color` |
| `places` | Places around the current position: sights, food, camping (sites, dump stations, water), supplies, culture, medical help, repair. Needs internet, see below. | `entity` (position, default `zone.home`), `color` |
| `switch` | Button that toggles the entity and shows its state. `button`, `input_button`, `scene` and `script` entities are triggered instead. | `name`, `color`, `hold` |

- `location` (weather widgets): an entity whose state is shown as the name of the place. If it
  is left empty, no place name is shown: the location of Home Assistant holds coordinates, not a
  name, and the app does not send the position anywhere to look one up. The name has to come
  from Home Assistant, for example from a sensor that an integration fills with a
  reverse-geocoded address. Such an integration sends the position to its service; which one to
  trust is your choice. See "A place name for the weather widget" below.
- `min`, `max`: range of a gauge or bar, 0 to 100 if omitted.
- `unit`: taken from the entity if omitted.
- `zones`: coloured ranges, written as `value:colour` pairs. Each colour applies from its value
  up to the next one: `"0:red, 20:yellow, 40:green"`.
- `color`: colour of a gauge or bar without zones, or of a switch that is on.
- `hold` (`switch` widgets and footer buttons): how many seconds the finger has to stay on the button
  before it acts, 0 to 5, for example 1.5. 0 or left out: a tap. The editor also takes a comma (1,5) and
  marks what is not a number from 0 to 5. See "Hold time" below.
- Colours: `red`, `orange`, `yellow`, `green`, `cyan`, `blue`, `purple`, `pink`, `white`, `grey`
  or a hex value such as `"#ff8800"`.

Besides these there are widgets made for one device, see "Widgets for one device" below.

Footer entries take `entity`, `name`, `color` and `hold` and behave like `switch` widgets. A tap calls
`homeassistant.toggle`, so lights and other entities that can be toggled work as well as switches.

### Hold time

With `hold` a touch in passing cannot switch anything. While the finger is down, a bar grows across the
button from left to right, in a weakened form of the state it leads to: the colour of the button when
it turns on, dark when it turns off. When the bar is full the button acts, with the finger still down.
Letting go earlier, sliding off the button or scrolling the tab cancels, and nothing is sent; so does any
change of the state in the meantime, for example when an automation opens the awning you are about to
open, or when the entity becomes unavailable. (Entities that are triggered, such as a `button`, have no
such state; there the hold goes on.) The button itself changes only when Home Assistant reports the new
state. Until then it shows `...` and the full bar, for 10 seconds at most (1 second for an entity that is
triggered), and holding it again does nothing, nor does holding another button of the same entity.

A hold time that cannot be used as it is never gets lost without a word. One below 0 or above 5 becomes
the nearest limit; what is not a number counts as none, so the button acts on a tap. The editor marks both
and says so when saving, and the log names the entity when a layout written by hand holds such a value.

```yaml
footer:
  - entity: switch.inverter
    name: Inverter
    color: orange
    hold: 1.5
```

## Widgets for one device

The widgets above show any entity of a kind. The ones in this section are made to measure for one
device: they work only when Home Assistant is set up in a certain way, and they depend on projects
outside this app, which can change. The editor lists them in a group of their own, "For one device".

### AFERIY P280 power bank

The type `aferiy_p280` shows the power bank in one card of full width:

- the battery level, behind it the level of each connected expansion battery (`+ 64 %`), and the net
  power into the battery: `+978 W` while it charges, `−23 W` while it is drained
- at the top right the time until it is full, or how long it still lasts
- three bars: DC in, AC in and Out, with the output of both kinds together

The AC in bar has two parts: green is what charges the battery, also given as a number, grey is what is
passed through to the AC loads. It tells how much of the shore power still reaches the battery.

The Out bar is as long as the two input bars. Its number, in the column of the other numbers, is everything
that goes out. The bar has two parts: blue on the left is the DC output, orange is the AC output. The line below gives both in
watts, each with a square in its colour: `DC 23 W`, `AC 808 W`. A part of a few watts next to a large one
is only a sliver of the bar; the number says it.

The bars end at 1200 W (DC in), 1800 W (AC in) and 3800 W (Out: 2800 W AC and 1000 W DC). Their scale is
compressed so that a few watts can be seen: a quarter of the full power fills half of the bar.

**What it needs.** The power bank connected through ESPHome with the component
[esp-fbot](https://github.com/ylianst/esp-fbot), with the entity names of the example in its README. No
helpers are needed.

```yaml
widgets:
  - tab: Power
    type: aferiy_p280
    entity: sensor.my_power_bank_battery
```

- `entity`: the battery level of the power bank, whose id ends in `_battery`. It stands for the whole
  power bank: the widget finds all other values by their names, which begin the same and end
  differently. Expansion batteries are shown by themselves when they are connected; nothing is chosen
  for them, and a second widget is only for a second power bank. Without an entity the editor does
  not save the widget; with any other entity the widget shows only a line that says which one to
  choose.
- `name`: the label, "Power bank" if omitted.

If you gave the values other names in your ESPHome configuration, the widget does not find them and
shows dashes.

**How the values are worked out.** Some names of the integration say something else than they mean:

| On the panel | Worked out from | Note |
|---|---|---|
| DC in | `_dc_input_power` | |
| AC in | `_total_input_power` − `_dc_input_power` | What is drawn from the mains |
| "... W charging" | `_ac_input_power` | Not the whole AC input: only the part that charges the battery |
| Out | `_output_power` | "Output" is everything, DC and AC |
| "DC ... W" | `_output_power` − `_total_output_power` | |
| "AC ... W" | `_total_output_power` | "Total Output" is the AC output only |
| Net power | `_total_input_power` − `_output_power` | |
| "full in" / "lasts" | `_time_to_full_charge` / `_remaining_minutes` | Below an hour in minutes, below two days in hours, then in days |
| Expansion batteries | `_battery_s1`, `_battery_s2` | Only while `binary_sensor` `..._connected_s1` or `..._connected_s2` is `on` |

**Good to know**

- For a few seconds after the mains come on, the values of the power bank do not fit together. The
  widget shows what arrives.
- A value that is not available is shown as a dash.
- The widget was not tried with solar power on the DC input, nor with an expansion battery. With solar
  connected the charging part of AC in may be wrong.
- It watches twelve entities; the whole panel can watch 64. The log names those that are left out.

## A place name for the weather widget

The weather widgets show a place name when `location` names an entity whose state is that name. Home
Assistant knows where it is, but only as coordinates, and the app does not send the position
anywhere. The name therefore has to be made in Home Assistant. One way that needs no account and no
key is Nominatim, the geocoder of OpenStreetMap. The configuration below was tried with Home
Assistant 2026.12; it goes into `configuration.yaml`. If that file already has a `template:`,
`rest:` or `automation:` key, add the entries under the existing key instead of writing the key a
second time; the last block can also be made in the automation editor.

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

## Places nearby

The `places` widget lists what is around the current position, nearest first, with distance and
compass direction. Seven categories can be chosen on the panel: sights, food, camping (motorhome
sites, campsites, dump stations, water points), supplies (supermarket, bakery, fuel, pharmacy,
gas bottles, laundry), culture (theatre, cinema, arts centres), help (hospitals first, then
doctors, dentists, pharmacies, vets) and repair (garages, car parts, tyres, DIY and hardware
stores, building supplies, tool hire, motorhome, camping and boat shops). The help list starts with the
European emergency number 112, which is shown also without internet. In Germany it also shows
116 117, the medical on-call service for cases that are not an emergency; advice lines of other
countries are not listed yet. The button on the right
changes the radius; while the list of the shown category loads it is filled with a bar, and it can be
tapped all the same. A tap on a place shows its details: address, opening hours, phone, website
and, where the map names one, the introduction of the Wikipedia article. Among the sights, the
ones with a Wikipedia article are marked with a star and listed first.

At most 60 places are listed: starred sights and hospitals before all others, then the nearest. When there
are more, the status line says up to which distance the list is complete, or "there are more" when the
map service had more places than it sends (400). A smaller radius then shows more of what is near.
"Position changed, tap to search" means that the position is now elsewhere and nothing was searched there
yet: tap the category. Without a tap the panel searches by itself, as described below.

The position is taken from `zone.home`, the location of Home Assistant, or from another entity
with `latitude` and `longitude` attributes (a device tracker, a person). On the road this is only
useful if something keeps that location up to date, for example an automation that calls
`homeassistant.set_location` with the values of a GPS receiver.

**This is the only widget that contacts the internet, and it is off unless you add it.**

- Places come from OpenStreetMap through a public Overpass server (overpass.private.coffee, then
  ovp.dresel.systems). The position in the request is rounded to about one kilometre; distances
  are worked out on the device. The app option `places_server` names a different Overpass
  server.
- A search over a large radius, above all for sights in a region with many of them, can be more than a
  public server manages. The panel then says that the search was too large for the map service: choose a
  smaller radius, or tap the category again later. The panel itself tries the same search again only once
  an hour. The places of an earlier list that lie within the chosen radius stay.
- Wikipedia is only asked for the article of a place you open; it never receives a position.
- Requests are made only while the widget is visible and the display is on: when a category is
  first shown, when a radius is chosen that the list at hand does not cover (half a second after the
  last tap), when the position has moved noticeably, and then at most every ten minutes. A smaller
  radius is mostly answered from the list that is there, without a request. A request under way is
  broken off when another radius is chosen, not when the display goes off or another tab is opened, but
  a further map server is only asked while the widget is shown. What was left undone is
  asked again when the widget is shown, without waiting ten minutes.
- Opening hours are shown as written in OpenStreetMap. The data is maintained by volunteers and
  can be incomplete or out of date. There are no ratings and no events.

Map data © OpenStreetMap contributors (ODbL). Wikipedia texts are licensed CC BY-SA.

## Trip meter

The `trip` widget does no maths on power values. It takes an entity that already counts up, for
example the integral sensor of the AC input in kWh, remembers its reading at "Start" and shows
how much has been added since. "Pause" holds the count, "Resume" continues it without counting
what happened in between, and a long press on "Zero" sets it back to 0. The count and its running
time survive restarts of the app and of the host. If the source is reset, the meter keeps what it
has counted and continues from the new reading.

With `price` set (cost per unit, for example 0.65 per kWh) the meter also shows what the count
costs, and the price can be changed on the panel itself: a tap on − or + changes it by 0.1 ct,
holding the button by 1 ct per step. The price set on the panel is kept, also across a reset of
the count. `currency` defaults to €. Only a single price is supported, no price tiers.

## Energy

The `energy` widget shows the sources that are set up in the Home Assistant energy dashboard
(Settings > Dashboards > Energy): solar production, grid consumption (shore power) and the home
battery. It reads their long-term statistics, so the sensors must measure energy (kWh), not power
(W). Consumption is calculated as solar + grid + battery discharge - battery charge - grid return.
The values are refreshed every five minutes.

Entities that are unavailable are shown with a dash.
