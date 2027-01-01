---
id: T-0081
title: Documentation: the app is found stopped with nothing in its log, and a net for it
type: docs
state: done
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: [pi_touch_display_light/DOCS.md, pi_touch_display_light/CHANGELOG.md, docs/PROJECT.md, docs/development/building.md]
commits: [a724379]
functional_test: confirmed
---

## Goal

On a host with little memory the app can be found stopped, with its watchdog switched on and no
closing line in its log. T-0015 showed the cause on the maintainer's device and T-0080 put a net
in place there: an automation in Home Assistant that starts the app when it is not running. The
documentation gets a part that lets a user recognise the case and build the same net.

## Context

What was shown (T-0015, 1 January 2027, one Raspberry Pi 5 with 1 GB, Home Assistant OS 18.5):

- The kernel of the host kills processes in a burst (its out-of-memory killer), among them the
  first process of the app's container. The container ends with SIGKILL, which no program can
  catch, so the app writes no closing line.
- The signs. App log: it ends with an `Alive:` line or any other, without `Stopped by signal`.
  The record of runs that the app prints at its start (see "Reading the log" in `DOCS.md`) shows a
  `start` line with no `stop` line before it. Supervisor log: `App Pi Touch Display Light exited
  with non-zero exit code 137`. Kernel log of the host (`ha host logs --identifier kernel`):
  lines `Out of memory: Killed process ...` at that time.
- The watchdog of the app reacts at once (`Watchdog found app Pi Touch Display Light is failed,
  restarting...`) and normally has the app back within a minute. In two of five bursts the same
  burst also ended the Supervisor; the Supervisor that comes back logs `Detected Supervisor
  restart` and starts no apps, and the app stays stopped.
- The app's own memory was 10.9 MB and steady; it is not the cause. Why the kernel kills although
  memory could be freed is not shown yet (T-0080). Do not state a cause for that in the
  documentation.

The net, as built and tried once on that device (the app had been stopped for hours; the
automation fired at the next ten-minute mark and the app ran two seconds later):

- The integration "Home Assistant Supervisor" has a binary sensor for each app that says whether
  it runs. It is disabled by default: Settings > Devices & services > Home Assistant Supervisor >
  the device "Pi Touch Display Light" > the disabled entities. In an English Home Assistant it is
  called "Running" and its id is `binary_sensor.pi_touch_display_light_running`; in another
  language the id differs, so say that the user has to take the id shown there.
- The automation:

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

- `addon` is the app's slug: the "Hostname" shown on the app's page in Home Assistant, with
  underscores in place of the dashes. For this repository it is `75012f75_pi_touch_display_light`;
  a fork has another one.
- The two minutes leave the watchdog its turn. The ten-minute trigger is for the case that the
  sensor misses a change while the Supervisor restarts.
- Good to know: an app stopped on purpose is started again within ten minutes, so switch the
  automation off for that. The sensor is refreshed only every few minutes, so the panel can be
  away for some minutes. The net does not remove the cause.

## Scope

1. `pi_touch_display_light/DOCS.md`, part "When something does not work": a third case after "A
   picture but no touch", named so that a user finds it (the app is stopped, its log has no closing
   line), with the signs, what happened in plain words, and the net with the YAML above. Correct
   the sentence "Both cases show in the app log" at the top of the part, which then no longer fits.
   Say that this was seen on one device with 1 GB of RAM.
2. `pi_touch_display_light/README.md` or the main `README.md`: only if one of them lists the cases
   of that part by name; then add the new one.
3. `docs/PROJECT.md`, "State": the line "Restarts without a closing log line are not explained
   (T-0015)" becomes: explained (T-0015): the host's out-of-memory killer ends the app and at times
   the Supervisor; what can be done outside the app is in T-0080. The version in the heading.
4. Version 0.7.5 in `config.yaml`, `ptdl.h` and `docs/PROJECT.md`, and a section 0.7.5 in
   `CHANGELOG.md`: the documentation describes what to do when the app is found stopped without a
   closing line in its log. No code changes.

## Acceptance criteria

- [x] `DOCS.md` has the new case with its signs, the explanation and the automation, and claims no cause for the kernel's kills
- [x] The YAML in `DOCS.md` is valid and is the one of this ticket
- [x] `docs/PROJECT.md` no longer calls the restarts unexplained
- [x] The version is 0.7.5 in every place, with a changelog entry
- [x] `python3 tools/check.py` passes

## Verification

Read the new part as a user who has never seen the fault. Run the check. Say what could not be
verified.

Done on 1 January 2027 by the builder:

- `python3 tools/check.py`: every step PASS (build, render, budgets, mock test, touch 66 of 66, YAML
  files, editor script, rules, tickets).
- The YAML block in `DOCS.md`, without its list indentation, is identical to the one of this ticket
  (compared by script) and parses.
- The new part was read as a user would read it.

Not verified, no Home Assistant here: how the "Documentation" tab shows the part (the YAML block is
inside a numbered list), the menu path to the disabled sensor, the way to create an automation and
switch it to YAML, and that the automation works as pasted from this page (T-0080 records one try of
the net on the maintainer's device).

## Functional test

- [x] The new part of the documentation is shown in the "Documentation" tab of the app in Home Assistant and can be followed step by step

## Log

- 2027-01-01 planner-fable: written from T-0015 and T-0080.
- 2027-01-01 planner-fable: draft -> ready
- 2027-01-01 wolkstein: functional test none -> pending
- 2027-01-01 wolkstein: ready -> in_progress. Branch ticket/T-0081
- 2027-01-01 ticket-builder: in_progress -> review. DOCS.md has the third case and the net; version 0.7.5
- 2027-01-01 planner-fable: review. One paragraph of the new part corrected by the planner, whose
  ticket had it wrong: a restart of the Supervisor alone does not leave the app stopped; it stays
  stopped when the Supervisor is ended between the watchdog's removal of the old container and
  the start of the new one (T-0015, correction of the same day). Otherwise accepted: the part
  states no cause for the kernel's kills, the YAML is the one that was tried on the device (with
  the English id of the sensor), and the README names the new case.
- 2027-01-01 wolkstein: finished ticket/T-0081 at 56b9bc40b4802245bceb783d400670537f70cec0
- 2027-01-01 planner-fable: review -> done
- 2027-01-01 maintainer: functional test, ticked item(s) 1. Read in the Documentation tab with 0.7.5: the part is shown and readable, the YAML as a grey block. The steps were not followed by hand, because the automation already exists on the device. Noted: the view offers no button to copy a code block; the frontend of Home Assistant has none for Markdown (its source read on 1 Jan 2027).
- 2027-01-01 maintainer: functional test pending -> confirmed

## Result

`DOCS.md` has a third case under "When something does not work": the app is stopped and its log has no closing line, with the signs in the three logs, what happened, and an automation for Home Assistant that starts the app when it is not running. It states no cause for the kernel's kills. The README names the case, `docs/PROJECT.md` calls the restarts explained. Version 0.7.5, documentation only.
