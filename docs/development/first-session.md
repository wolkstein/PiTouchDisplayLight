# The first Claude Code session

Step by step, from a fresh machine. The rules are in [CLAUDE.md](../../CLAUDE.md) and [workflow.md](workflow.md).

## 1. What must be installed

On Windows, all of it inside WSL (a Linux inside Windows), Claude Code included.

| Needed | Shows that it is there | For |
|---|---|---|
| Python 3.8 or newer | `python3 --version` | The tools under `tools/` |
| git | `git --version` | Cloning, commits, working trees |
| Docker on Linux | `docker --version`, and `docker info` without an error | `python3 tools/check.py` |
| Claude Code | `claude --version` | The session |

The Python tools of the project use only the standard library: no virtual environment and no
`pip install`. Without Docker only `tools/check.py` and the test tools do not work (no build, no
rendering, no check of a code change); tickets and documents do.

## 2. Get the repository

Without the right to push, which is everyone but the maintainer: fork it on GitHub, then clone
your fork (with your account name in place of `wolkstein`). On Windows, clone inside WSL.

```sh
git clone https://github.com/wolkstein/PiTouchDisplayLight.git
cd PiTouchDisplayLight
```

## 3. Install the agents and skills

```sh
python3 tools/tickets.py claude-setup
python3 tools/tickets.py claude-setup --check
```

The first copies the agents, the skills and a hook that shows the ticket status from
`tools/claude/` into your own `.claude/`, which is not part of the repository. It never replaces
a file that is already there. The second changes nothing and says whether each file is present,
missing or different. Run it again after a `git pull`.

## 4. Start Claude Code

Run `claude` in the folder of the repository, and choose the most capable model available to you
(`/model`): the main session plans, and `CLAUDE.md` asks for Fable or Opus.

## 5. Paste the first prompt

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

## 6. What a good first answer contains

- the documents it has read, by name: at least `docs/PROJECT.md` and `docs/development/workflow.md`;
- what `status`, `check` and `claude-setup --check` printed;
- the agents and skills it sees, the tools it could run, its model, and a list of what is ready
  and what is missing;
- no change to any file (`git status` shows nothing new).

## 7. What comes next

- Say what you want to work on, or type `/session-start`. Before you leave, type `/session-end`.
- Nothing is built without a ticket, however small the change.
- The maintainer pushes `main` and merges. You push a branch to your fork and open a pull
  request, see [CONTRIBUTING.md](../../CONTRIBUTING.md).

## When something is missing

| The answer says | Remedy |
|---|---|
| Documents not read, or `CLAUDE.md` not found | Start Claude Code in the folder of the repository, and ask it to read them |
| `status` or `check` does not run | Install Python 3.8 or newer; run from the folder of the repository |
| `check` reports problems | In a fresh clone there should be none: `git status` shows whether you changed something; if not, open an issue |
| `claude-setup --check`: missing | `python3 tools/tickets.py claude-setup`, then restart Claude Code |
| `claude-setup --check`: differs | Your own change, or an older template. For the template's version delete the file and run `claude-setup` |
| Agents or skills not visible | As for missing; if the files are there, restart Claude Code in the folder of the repository |
| python3 or git missing | Install it with the package manager of your Linux |
| docker missing or not usable | Install Docker; on Windows turn on its WSL integration. Your user must be allowed to run it without `sudo` |
| The model does not fit | Choose Fable or Opus with `/model`; if you have neither, let a person check the plans with more care |
