# Pi Touch Display Light

Draws a touch panel straight onto the display attached to the Home Assistant host. The panel
consists of tabs filled with widgets and an optional footer with switches that stays visible on
every tab. Everything is set up in the app configuration.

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
| `footer` | Up to 6 switches that stay visible below the tabs. |
| `drm_device` | DRM card, e.g. `/dev/dri/card1`. Empty = first card with a connected display. |
| `touch_device` | Input device, e.g. `/dev/input/event5`. Empty = first touch device. |
| `hardware_test` | Shows the test screen (colour bars, touch corners) instead of the panel. |

## Widgets

Every widget needs `tab`, `type` and `entity`. Widgets are half as wide as the display unless
`size: full` is set; they fill the tab from left to right, top to bottom.

| Type | Shows | Options |
|---|---|---|
| `weather` | Current weather, clock, hourly and daily forecast of a `weather` entity. Always full width. | |
| `gauge` | Round gauge with needle. | `name`, `unit`, `min`, `max`, `decimals`, `zones`, `color` |
| `bar` | Horizontal bar. | `name`, `unit`, `min`, `max`, `decimals`, `zones`, `color` |
| `value` | A number or a text state. | `name`, `unit`, `decimals` |
| `switch` | Button that toggles the entity and shows its state. | `name`, `color` |

- `min`, `max`: range of a gauge or bar, 0 to 100 if omitted.
- `unit`: taken from the entity if omitted.
- `zones`: coloured ranges, written as `value:colour` pairs. Each colour applies from its value
  up to the next one: `"0:red, 20:yellow, 40:green"`.
- `color`: colour of a gauge or bar without zones, or of a switch that is on.
- Colours: `red`, `orange`, `yellow`, `green`, `cyan`, `blue`, `purple`, `pink`, `white`, `grey`
  or a hex value such as `"#ff8800"`.

Footer entries take `entity`, `name` and `color`. A tap calls `homeassistant.toggle`, so lights and
other entities that can be toggled work as well as switches.

Entities that are unavailable are shown with a dash.
