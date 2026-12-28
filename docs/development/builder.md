# Building a ticket

For whoever builds a ticket: an agent of the ticket's tier, or a person. You build exactly one
ticket. `<you>` below is your agent name, or your own name.

## Before you start

1. Read the ticket (`tickets/T-nnnn-*.md`) completely.
2. Read [PROJECT.md](../PROJECT.md) and every file the ticket names under `context:`. Read
   other files only when the work leads you there.
3. The ticket must be `ready` (or `in_progress` if you continue it). Otherwise stop and report.
4. `python3 tools/tickets.py state T-nnnn in_progress --who <you>`

## While you work

- Do what the ticket says, within its scope. Follow the three project rules in their order:
  simplicity and low memory, robustness and little CPU time, Home Assistant security rating.
- Match the code around you: C11, the existing naming and comment style, fixed-size tables, no
  new dependency unless the ticket names it.
- For a bug: show the cause by evidence before you change anything (see "Debugging" in
  [workflow.md](workflow.md)). If you cannot, adding diagnostics and reporting is the result.
- Verify as the ticket says. [building.md](building.md) describes building, rendering and the checks.

## When something does not fit: stop and report

Stop when

- the ticket contradicts the code, the docs or itself;
- something it relies on is missing or works differently than described;
- the task needs files or decisions the ticket does not name;
- a check fails and the cause is not clearly within your scope;
- the only way forward would bend a project rule or leave the best practice.

Then:

1. `python3 tools/tickets.py state T-nnnn blocked --who <you> -m "what is wrong, what you tried, what you need"`
2. Report the same to whoever gave you the ticket, with the evidence: file and line, command
   and output. Leave your changes in the working tree, uncommitted, and say what state they
   are in.

This is expected and welcome. The planner has context you do not have, and will fix the ticket
or the plan together with you. What you must never do:

- work around the problem;
- narrow the scope without saying so;
- weaken or skip a check so that it passes;
- report something as verified that you did not verify.

## When you are finished

1. Tick the acceptance criteria that are met. One that is not met is a reason to report, not
   to tick it.
2. Under Verification, write what you actually ran and saw, and what you could not verify. You
   have no display hardware and no Home Assistant: name the checks the maintainer has to do on
   the device. Put each of them as a `- [ ]` item into the section `## Device check` (add it
   after Verification if the ticket has none) and run
   `python3 tools/tickets.py device T-nnnn pending --who <you>`. Do not tick these items.
3. If a user can notice the change: a line in `pi_touch_display_light/CHANGELOG.md`. Bump the
   version only if the ticket says so.
4. `python3 tools/tickets.py state T-nnnn review --who <you> -m "short summary"`
5. `python3 tools/tickets.py check` must pass.
6. Do not commit, and do not move the ticket to `done`: the review comes first. Report which
   files you changed, what you verified, and anything you noticed that deserves its own ticket.
