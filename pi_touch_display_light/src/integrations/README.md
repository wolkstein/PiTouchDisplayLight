# Integration widgets

The widgets in `src/` are general: they show any entity of a kind. An integration widget is made to
measure for one device or one integration. It works only when Home Assistant is set up in a certain
way, carries assumptions of its own about what the values mean, and depends on projects outside this
repository. That is why these widgets live apart from the standard ones (decision D-027 in
`docs/development/decisions.md`).

- Each has a folder `<name>/` with `ui_<name>.c`, `ui_<name>.h` and `REQUIREMENTS.md`.
- Its type name starts with the name of the device it was tried with, such as `aferiy_p280`.
- It never changes a standard widget, and no standard widget knows about it. What both need is a
  helper in `ui.c`, declared in `ui_common.h`.
- The user chooses one entity; the widget names the others it reads through the `entity` function of
  its record.
- Its texts are in a dictionary of its own, `ui_<name>_text.h` in its folder, which no other widget
  includes. English is always filled in and is what a language without an entry shows. A language may
  be given for this widget alone; how, is under "To add a language" in
  `docs/development/architecture.md`.
- A value that is missing is shown as a dash. The widget does arithmetic only where the integration
  leaves it to the user, and `REQUIREMENTS.md` says how.

`REQUIREMENTS.md` holds:

- the integration and where to get it, and the version or date the widget was written against
- every entity it reads, with its ending, its unit and what the value really means
- helpers the user has to create, if any
- known quirks
- what was not tried

The steps for adding one are in `docs/development/architecture.md`.
