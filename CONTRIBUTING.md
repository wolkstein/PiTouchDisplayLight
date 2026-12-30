# Contributing

Contributions are welcome, and so is development with AI assistance: this project is largely
built that way. What makes that work is the same thing that makes any contribution work here:
clear rules, a review of every change by someone other than its author, and debugging that
rests on evidence instead of guesses.

Before you start, please read:

1. [docs/PROJECT.md](docs/PROJECT.md): what the project is for and the rules it follows, in
   order of priority. A change that makes the panel heavier, less robust or less private needs
   a very good reason.
2. [docs/development/workflow.md](docs/development/workflow.md): tickets, sessions, review,
   debugging.
3. [docs/development/architecture.md](docs/development/architecture.md): where things are.

## In short

- Open an issue or write a ticket (`python3 tools/tickets.py new "Title"`) before larger work,
  so that the idea can be checked against the project rules first.
- One ticket per pull request where possible. The pull request contains the ticket, moved to
  `review`, with its verification written down honestly: what you ran, and what you could not
  check (for example anything that needs the display hardware).
- For a bug fix, the ticket shows the evidence for the cause, not only the change.
- `python3 tools/tickets.py check` must pass; CI runs it.
- The public issue "Functional tests" lists what still has to be tried for real, so it shows what has
  been tried and what has not; it is generated from the tickets.
- Everything in the repository is in English.
- Do not include personal data: no entity names, locations or raw logs of your installation.
- If an AI wrote the change, you are still its author: read it, understand it, and say in the
  ticket how it was verified.

## Maintainer

The project is maintained by Michael Wolkstein (aka Wolke), [@wolkstein](https://github.com/wolkstein). The maintainer decides what is merged, accepts
reviews, and is the one who can try changes on the real display.

## Licence

The project is licensed under the GNU General Public License, version 3 or later (see
[LICENSE](LICENSE)). By contributing you agree that your contribution is published under the
same licence.

## Using Claude Code

`CLAUDE.md` is read by Claude Code on its own and holds the rules. The `.claude/` folder is not
in the repository. `python3 tools/tickets.py claude-setup` installs the project's agents,
skills and a session-start hook into your own `.claude/`; the hook only runs
`tools/tickets.py status`.

Whatever AI tool you use: have it read the three documents named above before it does anything,
and have it tell you which ones it has read. An agent that starts on the first request without
them works from guesses, and it will not tell you unless you ask.

## Without Claude Code

Everything works with a text editor and Python 3. The ticket tool needs no packages.
