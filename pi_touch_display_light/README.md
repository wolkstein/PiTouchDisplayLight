# Pi Touch Display Light

A touch panel drawn straight onto the display attached to the Home Assistant host, without X11,
Wayland or a browser. It is meant for hosts with little RAM, such as a Raspberry Pi 5 with 1 GB
and the Raspberry Pi Touch Display 2; it was tested on one such setup, nothing else yet.

- Tabs with widgets: weather, energy, gauge, bar, value, switch, trip meter, places nearby
- A footer of buttons that stays visible on every tab, with an optional hold time
- A layout editor inside Home Assistant; changes show up without a restart
- Live values through the Home Assistant WebSocket API, about 10 MB of RAM

The tab "Documentation" describes the editor, the options, every widget and what to do when
something does not work. Source and issues:
[github.com/wolkstein/PiTouchDisplayLight](https://github.com/wolkstein/PiTouchDisplayLight)
