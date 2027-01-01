# Changelog

## 0.7.9

- The texts of the panel come from dictionaries, one for each widget as they are moved there, which
  prepares further languages. Nothing on the panel changes.

## 0.7.8

- Places: when a search fails, the log says why: one line for each map server that gave no list, with its name and
  what it answered (digits from the answer are masked, so no position gets there), and one line with the category
  and radius of the search.

## 0.7.7

- Places: a search that was too large for the map service, above all with a large radius, no longer shows as
  "Nothing found" for a day. The panel says that the search was too large, the log names what the service
  answered, and a tap on the category asks again.
- Places: after a change of the radius, only places within the chosen radius are listed, at once, also while
  a new search runs. A smaller radius is answered from the list that is there when it holds every place
  within it, without asking the map service; a search that is no longer needed is broken off.
- Places: a radius chosen on the button is asked for half a second after the last tap on it.
- Places: while the list of the shown category loads, the radius button shows a bar, as a switch that waits
  does. It can be tapped all the same.
- Places: the status of a list cut to 60 says how far it is complete ("60 places, complete up to 1.6 km"),
  or "60 places, there are more" when the map service itself had more than it sends.
- Places: when the position has changed and nothing was searched there yet, an empty list says "Position
  changed, tap to search" instead of "Nothing found".
- Places: Food starts with a radius of 5 km instead of 3, Culture with 10 instead of 15, so that the
  radius button comes back to these values.
- The app could crash when Home Assistant sent an entity update in a form it does not expect. Such an update
  is now ignored and named once in the log.
- Numbers and times that make no sense, from Home Assistant, a map server or a damaged file of the trip
  meters, are left out instead of being used: a forecast entry without a valid time, a place or a position
  outside the globe, a stored time out of range.
- Places: "1 place" instead of "1 places".

## 0.7.6

- A panel that had run for 49.7 days without a restart went wrong at that moment: after a lost connection
  it did not connect again, and it could flood Home Assistant with requests and its log with `Alive:` lines.
  The uptime it reports stays right too.
- A trip meter's price changed by a tap is saved at once: before, it was saved one tap late, so after a
  restart the price was the one before the last tap.
- A display that could not be switched on again stayed dark and took no touch until a restart of the app:
  now the switch-on is tried again, once a second.
- Places: while the details of a place are open, a touch no longer reaches the list and the buttons under
  them, and dragging the text scrolls it.
- Places: a category or a Wikipedia text no longer stays on "Loading ..." when several were asked for while
  a request was under way, and another radius chosen while loading is now asked for.
- Places: when the display is off or another tab is open by the time the first map server fails, the
  second one is no longer asked; the list is asked for again when the widget is shown. A Wikipedia
  article still waiting when its details are closed is no longer asked for.
- Editor: the entity chosen as "Position from" of a places widget is saved. Before, it was dropped without
  a word, and the widget used the location of Home Assistant.
- Editor: when the layout cannot be loaded, that is said and nothing can be saved. Before, an empty layout
  was shown, and saving it overwrote the real one. Nothing can be saved either while it is being loaded.
- A tab name longer than 31 bytes (about 31 letters) made a tab for every widget on it. It is now cut to
  that length, and the editor does the same when you leave the name's field.
- Editor: changing a widget's type to or from places clears its entity, so that the source of the position
  is chosen on purpose.

## 0.7.5

- The documentation describes what to do when the app is found stopped without a closing line in its
  log, with an automation that starts it again. No change to the app itself.

## 0.7.4

- AFERIY P280 power bank: the Out bar is as long as the two input bars, not the whole width of the card.
  Its number stands in the column of the other numbers. The line below the bar is unchanged.

## 0.7.3

- AFERIY P280 power bank: one bar "Out" instead of "DC out" and "AC out". It takes the whole width of the
  card and shows everything that goes out, the DC part in blue and the AC part in orange, with both in watts
  in the line below. The card is as high as before.

## 0.7.2

- The app store of Home Assistant now shows an icon, a logo and an introduction for the app, and the
  documentation says what to do when no display is found or the panel takes no touch.

## 0.7.1

- Hold time: any change of the entity's state during a hold now cancels it. Before, only a change to or from
  "on" did, so holding the button of a cover, a climate entity or a media player that changed meanwhile could do
  the opposite of what the bar showed.
- Hold time: holding a button again while it still waits for Home Assistant (`...`) does nothing. Before, it
  sent a second call, which could undo the first. The same holds for another button of the same entity.
- Hold time: the editor accepts a comma (1,5) as well as a point. A value that is not a number
  is marked and named when saving; before, it could get lost unnoticed, and the button acted on a tap. One
  below 0 or above 5 is saved as the nearest limit, marked and named as well. The log names a button whose
  `hold` is not a number from 0 to 5.

## 0.7.0

- Switch widgets and footer buttons can have a hold time (`hold`, 0 to 5 seconds): the finger has to stay
  on the button that long before it acts, and a bar growing across the button shows the progress. Letting go
  earlier, sliding off the button or scrolling cancels. Without it a tap acts as before.

## 0.6.2

- The editor marks a widget or footer button that still lacks an entity, and says at saving what it left out for that reason.

## 0.6.1

- The editor and the documentation say that the entity chosen for the AFERIY P280 widget stands for the whole power bank and that expansion batteries are shown by themselves.

## 0.6.0

- New widget `aferiy_p280` for the AFERIY P280 power bank connected through ESPHome: battery level, net
  power, time left or time to full, the levels of connected expansion batteries, and a bar for each of
  DC in, AC in, DC out and AC out. The AC in bar shows how much of the shore power charges the battery.
- It is the first of a new kind, widgets made for one device. The editor lists them in a group of
  their own, and the documentation says what they need.
- The log names every entity that is left out because the panel already watches 64.

## 0.5.5

- One mistyped entity id no longer leaves the whole panel without values. White space around an id
  is removed; an id that Home Assistant would not accept is left out and named in the log.
- When Home Assistant refuses the subscription to the entities, the log says so in words.
- The documentation describes how to get a place name for the weather widget from OpenStreetMap in Home Assistant.

## 0.5.4

- Every log line starts with the time of day, and the first line also names date and time zone.
- The app keeps a short record of its starts and stops across restarts and shows it in the log
  under "Earlier runs:". This is to find out when and how often the panel stopped.
- The documentation and the editor say that a weather widget shows a place name only when `location` names an entity.

## 0.5.3

- The log shows the system's memory: a start line "System: N MB RAM, N MB available", and the
  heartbeat gets "system N MB free". Heartbeats also at 5 and 20 seconds after the start. This is
  to find out whether a shortage of memory was behind the restarts without a closing log line.

## 0.5.2

- Places: new category "Repair" with garages, car parts, tyres, DIY and hardware stores, building
  supplies, tool hire, motorhome, camping and boat shops.
- Places: the categories are arranged in two rows, with the radius button next to them.

## 0.5.1

- Places: new category "Help" with hospitals (listed first), doctors, dentists, pharmacies and
  vets. It starts with the emergency number 112 and, in Germany, the medical advice line 116 117.

## 0.5.0

- New widget `places`: sights, food, camping (sites, dump stations, water), supplies and culture
  around the current position, with distance, direction, details and Wikipedia introductions.
  It is the only widget that uses the internet; see the documentation for what is sent where.

## 0.4.1

- Trip meter: the count no longer drops when the source goes down a little; a lower reading is
  treated as a reset of the source.
- Trip meter: warns when the chosen entity is a momentary reading (such as power in W) instead of
  a meter that counts up (such as energy in kWh).

## 0.4.0

- New widget `trip`: a resettable meter for a total such as shore power in kWh, with start, pause,
  resume and reset to zero. It keeps counting across restarts and can show the cost at a
  price per unit that is set on the panel with − and +.

## 0.3.2

- A tap on the switched-off display only wakes it and never switches anything, however short the tap is.
- If the app cannot act on a stop request within four seconds, it exits by itself and says so in the log.

## 0.3.1

- The editor follows the Home Assistant theme: colours, font, light or dark.
- A tapped button shows "..." until Home Assistant reports the new state.

## 0.3.0

- New layout editor in the Home Assistant sidebar ("Touch Panel"). It suggests the entities that
  exist in Home Assistant, and saving rebuilds the panel without restarting the app.
- The layout from the app configuration is only the starting point from now on: once a layout has
  been saved in the editor, the editor's layout is used.

## 0.2.3

- Connecting to Home Assistant no longer blocks the panel while Home Assistant or the Supervisor restart.
- More start-up messages in the log.

## 0.2.2

- No more drawing, and no more error messages in the log, while the display is switched off.

## 0.2.1

- New option `screen_off_minutes`: switches the display off when idle; a touch switches it on again.
- New widget option `location`: shows a place name in the weather widgets.

## 0.2.0

- The actual panel: tabs with widgets (weather, compact weather, energy, gauge, bar, value, switch)
  and a footer grid of buttons, connected live to Home Assistant.
- The hardware test of the earlier versions moved to the option `hardware_test`.

## 0.1.2

- Uptime in the log and on the test screen counts from the start of the app.

## 0.1.1

- The log says why the app stopped, and shows a sign of life every minute.

## 0.1.0

- First version: hardware test for display and touch.
