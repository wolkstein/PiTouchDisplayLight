# How we work

These rules apply to everyone who changes this repository: the maintainer, contributors, and AI
agents working for either. Their purpose is that the project stays understandable as it grows:
what was decided and why is written down, and every task is small enough to be done well by
someone who has only read what the task names.

## The idea

- **Every task is a ticket.** A ticket carries its own context. Whoever builds it has not seen
  the conversation it came from.
- **A planner writes tickets, builders build them.** The planner sees the whole project; a
  builder sees one ticket and the files it names.
- **Problems go back up.** A builder who finds that the ticket does not fit reality stops and
  reports. Working around the problem is the one thing a builder must not do.
- **Sessions have a beginning and an end.** A plan at the start, a review and a clean commit at
  the end.

## Roles

| Role | Who | Does |
|---|---|---|
| Planner | The maintainer together with the most capable model available (Claude Fable or Opus) | Understands the request, checks it against [PROJECT.md](../PROJECT.md), splits it into tickets, chooses tier and context, decides on escalations, reviews |
| Builder | An agent matching the ticket's tier, or a person | Builds exactly one ticket |
| Reviewer | The planner, or the `ticket-reviewer` agent with the planner deciding; for a ticket with `review: independent`, not the planner (see "Review") | Checks the result against the acceptance criteria and the project rules, see [reviewer.md](reviewer.md) |

A person working alone holds all three roles, one after the other. The separation still helps:
write the ticket before the code. For a contributor from outside, see "Contributions from outside".

## Tickets

Tickets are Markdown files in `tickets/`, managed with `tools/tickets.py` (Python standard
library only). `tools/tickets.py check` verifies all of them; CI runs it on every push.

### States

```
draft -> ready -> in_progress -> review -> done
                      |  ^
                      v  |
                   blocked            (any open state can also become: dropped)
```

- **draft**: an idea or a task that is not yet specified well enough to build.
- **ready**: goal, context, scope and acceptance criteria are written; the files under
  `context:` exist and fit the tier. A builder can start without asking anything.
- **in_progress**: someone is building it.
- **blocked**: the builder cannot go on. The last log entry says `BLOCKED:` and what is needed.
- **review**: built, with the verification written down. Waiting for the reviewer.
- **done**: all acceptance criteria ticked, result and commits recorded. Done tickets are not
  reopened; a follow-up is a new ticket that names the old one.
- **dropped**: will not be done; the result says why.

Builders move a ticket to `review` or `blocked`. Only the planner moves it to `done`.

### Working trees

Each ticket that an agent builds gets its own branch `ticket/T-nnnn` and its own git working
tree `.worktrees/T-nnnn`. That is the default as soon as an agent builds, and required when
more than one builder works at the same time. A small session may still work directly in the
main checkout with `tools/tickets.py state T-nnnn in_progress`.

The routine; `start`, `finish` and `abandon` run in the main checkout:

| Who | Does |
|---|---|
| Planner | Commits the `ready` ticket, then `python3 tools/tickets.py start T-nnnn` and gives the builder the path it prints. `start` sets the ticket to `in_progress`, commits it as `Start T-nnnn` and makes branch and working tree |
| Builder | Works only in the working tree and commits there; commits the move to `review` or `blocked` there too |
| Reviewer | Looks at `git diff main...ticket/T-nnnn` |
| Planner | `python3 tools/tickets.py finish T-nnnn` stages the squash merge of the branch |
| Planner | `git commit` of that: the change and the ticket in `review` |
| Planner | Records that commit's id under `commits:`, writes the Result, `state T-nnnn done`, commits `T-nnnn done` |
| Planner | `python3 tools/tickets.py finish T-nnnn --cleanup` removes working tree and branch |

**Who holds the ticket.** While the main checkout says `in_progress` and the ticket has a
working tree, the ticket file in the working tree is the truth: `status`, `list`, `next`,
`show` and the session commands read it and name the working tree, and `state`, `log` and
`test` refuse in the main checkout. The planner writes there too, for example the answer to
a blocker, and commits it there. As soon as `finish` has staged the squash, the main checkout
says `review` and holds the ticket.

**Sending work back.** Rework after a review happens in the working tree, before the squash is
committed: `git reset --merge` discards the staged squash, the builder continues, and `finish`
runs again. After the squash commit, further work is a new ticket.

**When something is in the way.**

- `finish` wants a clean working tree, `review` committed on the branch and nothing staged in
  the main checkout. On a conflict it changes nothing and names the files: merge the main
  branch into the ticket branch in its working tree, resolve, commit, and `finish` again.
- `finish --cleanup` removes only what is safe: the ticket is `done` and committed, the working
  tree is clean, and the branch is still at the commit that was finished.
- `python3 tools/tickets.py abandon T-nnnn` shows what would be lost; with `--yes` it removes
  working tree and branch. The ticket with its log comes back to the main checkout, as `ready`
  (a `blocked` one stays `blocked`), for the planner to commit.

Working trees are made from WSL and are to be used from WSL: they store absolute paths.

### Functional test

A functional test is a real test, to a written instruction, on the thing that was made. Here
that is mostly the real display, on which much of this project can only be confirmed. It is
tracked beside the state, in the front matter key `functional_test`, so that a ticket can be
`done` while something still has to be tried:

| `functional_test` | Meaning |
|---|---|
| `none` (also when the key is absent) | Nothing is waiting for a test |
| `pending` | The maintainer still has to try what `## Functional test` lists |
| `confirmed` | Everything listed there was tried and worked |

The section `## Functional test` holds one checklist item (`- [ ]`) for each thing to try; it is
required for `pending` and `confirmed`. `tools/tickets.py list --tests` shows what is open,
and `status` names the tickets. After a successful try, tick the item; when all are ticked,
run `python3 tools/tickets.py test T-nnnn confirmed`, which refuses while one is open. A
try that fails does not reopen a done ticket: leave the item unticked and write a new ticket
that names the old one.

**A round of tests.** The longer the list of open tests, the harder a late finding is to place,
so they are also worked through together; `status` says that a round is due when more than 10
tickets wait.

1. `python3 tools/tickets.py testplan` prints every open item as one Markdown document with
   checkboxes, newest ticket first, the items numbered as in their ticket (`--title TEXT` sets
   the heading). It is generated each time and never stored or committed: the tickets are the
   only place where a result is recorded.
2. The maintainer tries the items.
3. For what worked, `python3 tools/tickets.py test T-nnnn tick N [N ...]` (`-m "note"` adds a
   remark to the log), or the maintainer reports to the planner, who runs it.
4. When all items of a ticket are ticked, `test T-nnnn confirmed`.

**The round on GitHub.** The open items also stand in the issue "Functional tests" (label
`functional-tests`), where a box is ticked with one touch, for example on a tablet beside the
thing under test. The workflow `tests.yaml` writes the issue after a push to `main` that changes
a ticket or the tool, and on request (`workflow_dispatch`, on `main` only); it keeps the ticks that are not read
back yet. The issue is as public as the repository: it shows what has been tried and what has not.
What is ticked in its ticket stays in the list, struck through, and confirmed tickets stay in a
folded part at the end (the oldest are left out when the body would get too long for GitHub).

1. Tick in the issue what was tried and worked. Leave the rest, also what failed.
2. `python3 tools/tickets.py testplan --from-issue` ticks the same items in the tickets, with the
   log note "ticked on GitHub" (`--dry-run` only prints what it would do). It sends the token in
   `GITHUB_TOKEN` when that is set; a private repository needs one. It commits nothing: look at
   the result, run `test T-nnnn confirmed` for the tickets it names as complete, commit and push.
3. A mark names an item by its number (`T-0057.3`), so a tick also counts only while the text
   after the mark is the item's text in the ticket. When an item was reworded, moved or renumbered
   since the list was written, its tick is not taken and the mark is named (by `--from-issue`, and
   in the log of the workflow when the list is written anew): tick it again in the new list. So
   read the ticks back before you change the items of a ticket.

### Tiers

The tier says how demanding a ticket is and limits how much it may ask its builder to read.

| Tier | Context budget | Builder agent | Model | Typical work |
|---|---|---|---|---|
| `small` | 60 kB | `ticket-builder-small` | Haiku | One function or text, a clear recipe, no design decisions |
| `standard` | 180 kB | `ticket-builder` | Sonnet | A feature or fix within known structures |
| `complex` | 450 kB | `ticket-builder-complex` | Opus | Work across modules, new structures, concurrency, protocols |

The budget counts the bytes of the files named under `context:`. It is deliberately well below
the context window: the builder also needs room for the ticket, its own work and tool output.
If a ticket does not fit, split it or name fewer files (for a long file, say which section
matters). Raising the tier is the last choice.

### Quick tickets

`python3 tools/tickets.py new "Title" --quick` makes a ticket of tier `small` with a compact
template: each section holds a short prompt line, Scope is pre-filled with "Only what the goal
says." and the one acceptance criterion repeats the title. It still needs goal, context and the
files under `context:` before it can become `ready`, and it goes through the same review.

Use a quick ticket only when all of these hold: the change is one place in one file, it makes
no design decision, and nothing a user has to learn changes. When in doubt, write a normal
ticket; a quick ticket that turns out bigger is split or replaced, not stretched.

### What makes a ticket good

- **Goal**: what and why, for a reader without the history.
- **Context**: how the affected part works today, decisions already taken and their reasons,
  what was tried and failed. This is where knowledge from the planning conversation goes.
- **Scope**: what belongs to it and what does not.
- **Acceptance criteria**: observable results as a checklist.
- **Verification**: how to check. After the work: what was actually run, and what could not be
  verified. Much of this project needs the real display; say so plainly rather than claiming
  more than was checked.
- **Tooling of the builder**: do not tell a builder to delete what it made to verify its work
  (a script, a test build, a harness). It leaves it outside the repository and names it in its
  report; the planner decides whether it comes into the repository, through a ticket.
- **`review:`**: `planner` (also when the key is absent) or `independent`. Set `independent`
  for a ticket whose fault could switch a real load, lose data, send data out of the device,
  or lower the security rating; in doubt, set it. See "Review".
- **`context:`**: the files to read. Always include `docs/PROJECT.md` for anything that adds
  behaviour, and `docs/development/architecture.md` for anything that touches structure.

## Escalation

A builder stops and reports back when:

- the ticket contradicts the code, the docs or itself;
- something the ticket relies on is missing or works differently than described;
- the task turns out to need files or decisions the ticket does not name;
- a check fails and the cause is not clearly inside the ticket's scope;
- the only way forward would bend a project rule or leave the best practice.

Reporting means: `tools/tickets.py state T-nnnn blocked -m "what is wrong, what was tried, what
is needed"`, then a short report to whoever assigned the ticket. Work done so far stays
uncommitted (in the main checkout) or is committed on its branch (in a working tree) and is
described in the log.

The planner then decides together with the builder's findings: correct the ticket, add context,
split it, raise the tier, or change the plan. An escalation is a normal and welcome event; it
usually means the context was incomplete, which is the planner's to fix. What is never
acceptable: a workaround nobody asked for, a silently narrowed scope, a check that was skipped
or weakened to make it pass, or a result reported as verified when it was not.

## Size and memory limits

`tools/check/budgets.json` limits the size of the executable, the size of the image and the peak
memory of a render; the `budgets` step of `tools/check.py` enforces them. Only the planner decides
to raise a limit. A builder whose change exceeds one does not edit the file but stops and reports
(see "Escalation"), with the measured value. When the planner decides to raise it, the reason goes
into the ticket, and the new limit, the measured value and the date into `budgets.json`, in the
same commit as the change that needs it.

## Review

Nothing becomes `done` without a review by someone other than the one who built it. Development
with AI is welcome here, and this is what makes it safe: the builder's own report is not the
check.

The reviewer reads the change itself, not its summary, and checks it against the acceptance
criteria and against [PROJECT.md](../PROJECT.md): does it do what was asked, no less and no
more; is it correct; does it keep the panel small, robust and private; is the verification
honest and repeatable. Findings go back to the builder through the ticket's log. The planner
decides when a ticket is done.

**Independent review.** A planner who reviews a ticket it wrote itself is tied to its own
specification. A ticket with `review: independent` (when to set it: "What makes a ticket good")
is therefore reviewed by the `ticket-reviewer` agent, or by a person who is neither its builder
nor the planner. The reviewer gets the ticket and the change, not the planner's opinion of it.
The planner decides, and writes a section `## Review` into the ticket: the reviewer's verdict
and findings, and what was decided about each finding. `check` refuses such a ticket as `done`
without that section; `list` and `status` mark it while it waits for its review.

## Debugging

The panel runs unattended on a device nobody watches. A fault that is not understood will come
back. So:

1. **Evidence before a fix.** Reproduce the fault, or find the log line or measurement that
   shows its cause. Write that evidence into the ticket.
2. **If there is no evidence, get some first.** Make the program say more: a log line at the
   decision that matters, a counter in the heartbeat, a check that fails loudly. Shipping
   diagnostics is a valid result of a ticket; guessing is not.
3. **One cause, one change.** Do not bundle several speculative fixes; afterwards nobody knows
   which one mattered.
4. **A fix made without proof is recorded as a guess.** Its ticket, or a follow-up, stays open
   until the effect is confirmed where the fault occurred, usually on the device.
5. **Confirm the fix the way the fault was seen.** If it showed on the device, a local test is
   not the confirmation; say what the maintainer has to try.
6. **Keep the diagnostics** that proved useful, as long as they cost nothing at runtime. The
   log is the only window into the running panel: every start, stop, connection change and
   failure must leave a line that says what happened and why.
7. **Write down what was ruled out,** with how. That saves the next person the same path.

Tools for this are described in [building.md](building.md): rendering into a picture, running against
a mock server, valgrind for lifetime errors.

## Decisions

Decisions that shape the project, with their reasons, are recorded in
[decisions.md](decisions.md). A ticket must not contradict one silently: a ticket that changes
a recorded decision says so in its Context and updates the entry in the same commit. Changing
one is for the planner and the maintainer to decide, not for a builder.

## Sessions

Sessions are the maintainer's sittings: one session is one sitting of work, with or without an AI.
A contributor from outside may use them, with or without an AI, and is not asked to; that is the
contributor's own choice. A session starts with a plan and ends with a review and a clean commit
state. If the previous session was left without a review, the tool says so and refuses to start a
new one; the review is then caught up first.

### Starting a session

1. Read `docs/PROJECT.md` and this file, unless you have in this sitting. An AI agent reads them in
   every session and says in its first answer which documents it has read; `CLAUDE.md` lists
   what else to read before building, reviewing or writing a ticket that changes code.
2. Run `python3 tools/tickets.py status`.
3. If it reports a session that was left without a review: say so, and do that review with the
   user first. Reconstruct it from `git log` since that session's date and from the tickets it
   names; write it into the Review section of that session file; run
   `python3 tools/tickets.py session end`; commit `tickets/`.
4. Run `python3 tools/tickets.py session start`.
5. Plan with the user, briefly:
   - What is this session for? Check it against `docs/PROJECT.md`, in particular the three
     rules in their order.
   - Which existing tickets does it cover (`python3 tools/tickets.py list`)? What is new?
   - Is anything blocked that the user can unblock now (a log, a test on the device)?
   - For each new task, write a ticket (`python3 tools/tickets.py new ...`): goal, context,
     scope, acceptance criteria and verification, complete enough that a builder who has not
     seen this conversation can do it. Name the files to read. Choose the smallest tier that
     fits. Move it to `ready` when it is complete; the tool refuses if something is missing.
6. Write the plan into the session file (what, which tickets, in which order) and list the
   tickets in its `tickets:` line.
7. Then start: `python3 tools/tickets.py next` shows what can be built and by which agent.

Keep the planning proportionate: a few minutes for a small session. It is not optional,
though: nothing is built without a ticket.

### Ending a session

1. `python3 tools/tickets.py session show` and `git status`.
2. `python3 tools/tickets.py session show` also lists the tickets that were blocked since the
   session began, each with its `BLOCKED:` text. For each, the review says what was missing in
   the ticket, so that the next ticket is better. Nothing is enforced beyond printing.
3. For every ticket the session touched:
   - built: it is reviewed by someone other than its builder (the planner, or the
     `ticket-reviewer` agent reports and the planner decides). When accepted, record result
     and commits in the ticket and move it to `done` (from a working tree: see
     "Working trees"). With `review: independent` the review is not the planner's own, and the
     ticket needs its `## Review` section before `done`;
   - not finished: move it back to `ready`, or to `blocked`, with a log entry that lets
     someone continue without this conversation;
   - nothing may stay `in_progress`.
4. Commit what belongs together: code, docs, changelog and the ticket. Nothing outside
   `tickets/` may stay uncommitted; if something should not be committed, tell the user and
   put it aside.
5. Write the Review section of the session file:
   - what was done (tickets, versions);
   - what was verified and how, and what the maintainer still has to try on the device
     (`python3 tools/tickets.py list --tests`);
   - what stays open, and which ticket holds it;
   - what was learned that the next session should know. A lasting rule or fact also goes
     into `docs/` or `CLAUDE.md`.
6. `python3 tools/tickets.py session end`, and fix whatever it reports.
7. Commit `tickets/`. Tell the user what is ready to push; pushing `main` publishes a release
   when the app changed. When a release is about to be pushed and functional tests are open,
   offer the test plan (`python3 tools/tickets.py testplan`, see "Functional test").

## Commits and releases

- English, imperative subject, the reason in the body. Name the ticket: `(T-0017)`.
- One logical change per commit. Code, its docs and its ticket update belong together.
- A change a user can notice gets a line in `pi_touch_display_light/CHANGELOG.md` and a version
  bump in `config.yaml` and `ptdl.h`. Pushing to `main` builds and publishes that version.
- Never commit secrets, tokens, or personal data such as entity names, locations or logs from a
  private installation. Logs in tickets are reduced to the lines that matter.

## Contributions from outside

For everyone but the maintainer, with or without an AI:

- A pull request for a typo or a single sentence needs no ticket from its author. The maintainer
  writes a quick ticket when taking it over, so that in `main` nothing is without a ticket.
- Anything larger starts with an issue or a ticket, so that the idea is checked against the project
  rules before work is done.
- Sessions (see "Sessions") are the maintainer's sittings. A contributor may use them, with or
  without an AI, and is not asked to; that is the contributor's own choice.
- Tier and kind of review are set by the maintainer or the planner, not by the contributor.
- Whatever the way: before it is merged, the change passes the checks
  (`python3 tools/tickets.py check`, and `python3 tools/check.py` for a change to the app or the
  tools), and it is reviewed by someone other than its author.

No AI is needed: the tickets are text files, and `python3 tools/tickets.py` manages them. What must
be installed to build and check is in [building.md](building.md).

## With Claude Code

`CLAUDE.md` holds the rules Claude Code reads on its own. The `.claude/` folder is not part of
the repository; everyone keeps their own. `python3 tools/tickets.py claude-setup` copies the
project's agents (three builders, one reviewer), its skills (`/session-start`, `/session-end`,
`ptdl-dev`) and a hook that shows the ticket status at session start from `tools/claude/` into
your `.claude/`, without overwriting what is already there. They are a convenience; the rules
themselves are in `docs/`.
