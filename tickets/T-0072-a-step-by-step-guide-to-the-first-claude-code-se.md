---
id: T-0072
title: A guide to the first Claude Code session, with a first prompt that checks the setup
type: docs
state: done
tier: standard
review: planner
created: 2026-12-30
updated: 2026-12-30
depends: []
context: [CONTRIBUTING.md, README.md, CLAUDE.md, docs/development/workflow.md, docs/development/architecture.md, docs/development/building.md, tools/tickets.py]
commits: [9743331]
functional_test: pending
---

## Goal

Someone who has cloned the repository and installed Claude Code should get from there to a
first working session without asking anybody: a guide that names each step in order, and a
first prompt to paste, with which the session itself checks that it has everything and says
what is missing. Wish of the maintainer of 30 December 2026, after a friend cloned the
repository and started a session by the documents alone: it worked, but left questions.

## Context

- What exists: `CONTRIBUTING.md` has a part "Using Claude Code" of two paragraphs; `CLAUDE.md`
  tells the agent what to read; `python3 tools/tickets.py claude-setup` copies `tools/claude/`
  (four agents, the skills `session-start`, `session-end`, `ptdl-dev`, and `settings.json` with
  a hook that runs `tools/tickets.py status` at the start of a session) into `.claude/`. No
  document puts these into an order, and none says what a good first answer looks like.
- `claude-setup` never replaces a file that is already there; it prints `kept your own ...` for
  one that differs. So an installation goes stale without notice when `tools/claude/` changes.
  Seen on 30 December 2026 in the maintainer's own checkout: `.claude/skills/session-start/
  SKILL.md` differs from the template, and nothing had said so. There is no way to ask for the
  state without installing.
- Decision D-024: `.claude/` is not part of the repository and belongs to each developer. The
  guide and the check respect that: nothing overwrites a file there.
- What a session needs: Python 3.8 or newer and git for the ticket tool; Docker on Linux for
  `python3 tools/check.py` (`docs/development/building.md`); on Windows the work happens in WSL
  (working trees store absolute paths, `workflow.md`, "Working trees"). The planner should run
  on the most capable model (`CLAUDE.md`, "Planning and building"); builders get their model
  from the agent files.
- A newcomer has no right to push. Their way is a fork and a pull request (`CONTRIBUTING.md`).
- `tools/tickets.py` has 1263 lines of the 1300 that `tools/check/budgets.json` allows.

## Scope

1. `python3 tools/tickets.py claude-setup --check`: changes nothing, prints for every file of
   `tools/claude/` whether `.claude/` has it, lacks it, or has a different one, then one summary
   line; exit code 0 when all are present and equal, 1 otherwise. A file that differs is named
   with the hint that it may be the developer's own change, and how to take the template's
   version (delete the file, run `claude-setup`). Also in the usage text at the top of the file.
   At most about 20 lines; if the limit of lines would be passed, stop and report.
2. A new document `docs/development/first-session.md`, at most about 90 lines, in this order:
   - what must be installed, with the command that shows each (`python3 --version`,
     `git --version`, `docker --version`, `claude --version`), and what does not work without
     Docker (only `tools/check.py`; tickets and documents do);
   - clone (or fork and clone), Windows: inside WSL;
   - `python3 tools/tickets.py claude-setup`, then `claude-setup --check`;
   - start Claude Code in the folder of the repository, and choose the most capable model
     available;
   - the first prompt, as one block to copy (text below);
   - what a good first answer contains, so that the reader can tell: the documents it read by
     name, the output of `status`, the result of the checks, and no change to any file;
   - what comes next: say what you want to work on, or `/session-start`; before leaving,
     `/session-end`; nothing is built without a ticket; the maintainer pushes and merges;
   - what to do when something is missing (each item of the prompt's list with its remedy).
3. The first prompt, to be used word for word unless a fact in it proves wrong:

   ```
   This is my first session in this repository. Before anything else, check that this session
   has what it needs, and change nothing while you do:
   1. Read the documents that CLAUDE.md names under "Every session" and tell me which ones you
      have read.
   2. Run `python3 tools/tickets.py status`, `python3 tools/tickets.py check` and
      `python3 tools/tickets.py claude-setup --check`, and tell me what they say.
   3. Say which agents and skills of this project you can see (the three ticket builders, the
      ticket reviewer, /session-start, /session-end) and which are missing.
   4. Check that python3, git and docker can be run here, and say what will not work without
      the ones that are missing.
   5. Say which model you are, and whether that fits the planner's role in CLAUDE.md.
   Then give me a short list: what is ready, what is missing, and how to fix each missing thing.
   Do not start any work yet.
   ```
4. Links to the new document: one line in `README.md` under "How this project is built", and
   `CONTRIBUTING.md`, "Using Claude Code", which then keeps only what the guide does not say.
   `docs/development/architecture.md` names the new file in its table (row `docs/development/`).
   `CLAUDE.md`: the sentence on `claude-setup` also names `--check`.

Not part of it: changing what `claude-setup` installs or making it overwrite; a guide for other
AI tools; the template repository (T-0058 takes the guide over).

## Acceptance criteria

- [x] `claude-setup --check` reports present, missing and differing files, changes nothing, and its exit code is 0 only when everything is present and equal
- [x] `claude-setup` without the option behaves as before
- [x] `docs/development/first-session.md` holds the steps in the order of Scope 2 and the prompt of Scope 3
- [x] Every command named in the guide exists and was run once; every link points to a file that exists
- [x] README, CONTRIBUTING, CLAUDE.md and the architecture table point to the guide as in Scope 4
- [x] `python3 tools/check.py --quick` passes (the step `rules` warns for no new file over its limit)

## Verification

Try `--check` in three states of a scratch copy of the repository outside it: no `.claude/`, a
complete one, one with a changed and a missing file; show the output and the exit codes.
`python3 tools/tickets.py check`, `python3 tools/check.py --quick`. After the work: what was
actually run, and what was not verified. Not verifiable by a builder: whether a fresh Claude
Code session answers the prompt as the guide says; that is the functional test.

Run by the builder, 30 December 2026:

- A local clone of the branch with the change copied over it, in the session scratchpad:
  `claude-setup --check` without `.claude/`: 8 lines `missing`, "0 present, 8 missing, 0 different",
  exit 1, no `.claude/` made. After `claude-setup` (8 installed): "8 present", exit 0. With one
  line added to the session-start skill and `ticket-reviewer.md` removed: `differs` and `missing`
  lines, "6 present, 1 missing, 1 different", exit 1, checksums of `.claude/` unchanged.
  `claude-setup` then installed the missing file and printed `kept your own ...` as before.
- `tools/tickets.py` has 1282 lines (limit 1300); the guide has 92 ("about 90").
- Commands of the guide run: `python3 --version` (3.12.3), `git --version`, `docker --version`,
  `docker info`, `claude --version` (2.1.358), `git clone` of the public URL and `git pull` in it,
  `status` and `check` there (0 problems, no session open, no file changed).
- Relative links of the guide, README, CONTRIBUTING and architecture.md: all files exist.
- The tools import only the standard library and two modules of `tools/` itself.
- `python3 tools/check.py --quick`: all steps PASS (touch skipped). The full `python3 tools/check.py`, in state
  `review`: all steps PASS (touch 66 of 66).

Not verified: `claude` started interactively, `/model`, `/session-start`, `/session-end`, forking
on GitHub, Windows without an existing setup, Python 3.8 itself, and whether a fresh session
answers the prompt as the guide says (functional test).

## Functional test

- [ ] In a fresh clone, following the guide step by step leads to a first session without a question left open
- [ ] The first prompt, pasted into a new session, gets an answer with the documents read, the three commands' results, the agents and skills seen, the tools found and the model; no file is changed
- [x] `claude-setup --check` in the maintainer's checkout names the session-start skill that differs

## Log

- 2026-12-30 planner-fable: written on the maintainer's wish. The prompt asks for facts a
  session can check itself; what it cannot know (whether the reader may push) is in the guide.
- 2026-12-30 planner-fable: functional test none -> pending
- 2026-12-30 planner-fable: draft -> ready
- 2026-12-30 wolkstein: ready -> in_progress. Branch ticket/T-0072
- 2026-12-30 ticket-builder: in_progress -> review. claude-setup --check, docs/development/first-session.md and the links to it
- 2026-12-30 wolkstein: finished ticket/T-0072 at 484f60f725838f91dcd5e3a4a5d30bdeb0b18dd6
- 2026-12-30 planner-fable: review, accept. Read the change to the tool line by line and the
  guide in full; `--check` only reads and compares bytes, the install path is unchanged.
  `python3 tools/check.py --quick` on the squashed change: all steps pass. The builder's two
  choices are right (the test tools need Docker too; `docker info` shows that Docker is usable).
  Left for later, from the builder's report: the guide does not say that git needs a name and
  an address before the first commit; and a clone made while the maintainer's session is open
  would tell the newcomer that a session was left without a review.
- 2026-12-30 planner-fable: functional test, ticked item(s) 3. Run by the planner in the maintainer's checkout: 7 present, 0 missing, 1 different, and the different one is .claude/skills/session-start/SKILL.md.
- 2026-12-30 planner-fable: review -> done

## Result

`docs/development/first-session.md` (92 lines) leads from a fresh machine to a first session: what must be installed and how to see it, clone, `claude-setup`, starting Claude Code, the first prompt, what a good first answer contains, what comes next, and a table of remedies. `python3 tools/tickets.py claude-setup --check` changes nothing and says for every file of `tools/claude/` whether `.claude/` has it, lacks it or has a different one; exit code 1 unless all are present and equal. README, CONTRIBUTING, CLAUDE.md and the architecture table point to the guide. `tools/tickets.py` has 1282 of 1300 lines. No version change: nothing in the app changed.
