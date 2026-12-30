# AFERIY P280 power bank

## Integration

ESPHome with the external component [`github://ylianst/esp-fbot`](https://github.com/ylianst/esp-fbot)
(Apache-2.0), as it was on 29 December 2026. Its description names power stations by FOSSiBOT and
SYDPOWER and the AFERIY P210 and P310. The P280 is not in that list; it works on the device this
widget was written for.

The component does not fix the names of the entities. They are the `name:` lines of the user's ESPHome
YAML; the widget expects those of the example in the component's README. Whoever renamed them there
has other endings, and the widget does not find the values.

## Entities

All begin with the same prefix, the device name that ESPHome puts in front. The user chooses the
battery level; the widget takes its id without `_battery` as the prefix.

| Ending | Domain | Unit | What it really is |
|---|---|---|---|
| `_battery` | `sensor` | % | Battery level. The chosen entity |
| `_battery_s1`, `_battery_s2` | `sensor` | % | Level of the expansion batteries; `unknown` when none is connected |
| `_connected_s1`, `_connected_s2` | `binary_sensor` | | `on` when that expansion battery is connected |
| `_total_input_power` | `sensor` | W | Everything that comes in, DC and AC |
| `_dc_input_power` | `sensor` | W | DC input |
| `_ac_input_power` | `sensor` | W | **Not** what is drawn from the mains: only the part of it that charges the battery |
| `_output_power` | `sensor` | W | Everything that goes out, DC and AC |
| `_total_output_power` | `sensor` | W | Despite its name the AC output only |
| `_remaining_minutes` | `sensor` | min | Time left; 0 while charging |
| `_time_to_full_charge` | `sensor` | min | Above 0 only while charging |

The meanings were observed with AC input and loads on both outputs.

What the widget works out:

- AC in = total input - DC input. Its two parts: `_ac_input_power` charges the battery, the rest is
  passed through to the AC loads.
- Out = output. Its two parts: AC = total output, DC = output - total output. Both values are rounded to
  whole watts first, so that the two parts add up to the number of the row. While one of the two is not
  available, the row and both parts show a dash.
- Net power into the battery = total input - output.

"Remaining Hours" and "Net Charging Power" are template sensors of the component's example, not values
of the device. The widget does not read them.

## Full scales

From the manufacturer's data sheet: DC in 1200 W (two inputs of 600 W), AC in 1800 W, AC out 2800 W.
The DC outputs add up to 836 W; 1000 W are counted for them. The output has one bar for both, with a
full scale of 3800 W. A bar is as long as the square root of its share of the full scale, so that a few
watts can be seen; the two parts of the output bar share its length in proportion to their watts.

## Helpers to create

None.

## Quirks

- For a few seconds after the mains come on the values do not fit together. The widget shows what
  arrives and does not smooth. What would be negative is shown as 0, except the net power.
- The level of an expansion battery says nothing about whether one is connected; only the "connected"
  entities do.

## Not tried

- Any DC input. Whether `_ac_input_power` still holds only the AC part of the charging while solar
  power is connected is not confirmed.
- An expansion battery.
- Any other model. The full scales are those of the P280.
