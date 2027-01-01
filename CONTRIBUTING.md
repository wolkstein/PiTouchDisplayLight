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
4. [docs/development/building.md](docs/development/building.md): what you need to install, and how
   to build and check.

Translations of a widget into a further language are a welcome contribution, also for one widget alone:
see [To add a language](docs/development/architecture.md#to-add-a-language).

## How a contribution gets in

- A pull request for a typo or a single sentence needs no ticket from you. The maintainer writes a
  quick ticket when taking it over, so that in `main` nothing is without a ticket.
- Anything larger starts with an issue or a ticket (`python3 tools/tickets.py new "Title"`), so that
  the idea is checked against the project rules before work is done.
- Sessions are the maintainer's sittings. You may use them, with or without an AI, and you are not
  asked to: that is your own choice.
- The tier of a ticket and the kind of review are set by the maintainer or the planner, not by the
  contributor.
- Whatever the way: before it is merged, the change passes the checks
  (`python3 tools/tickets.py check`, and `python3 tools/check.py` for a change to the app or the
  tools), and it is reviewed by someone other than its author.

## In short

- For anything larger than a typo or a sentence: one ticket per pull request where possible. The
  pull request contains the ticket, moved to `review`, with its verification written down honestly: what you ran, and what you could not
  check (for example anything that needs the display hardware).
- For a bug fix, the ticket shows the evidence for the cause, not only the change.
- CI runs `python3 tools/tickets.py check`, and CodeQL reads the code of a pull request; what it finds is
  looked at in the review.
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

Setting it up and starting the first session, step by step:
[docs/development/first-session.md](docs/development/first-session.md). `CLAUDE.md` is read by
Claude Code on its own and holds the rules. The installed session-start hook only runs
`tools/tickets.py status`.

Whatever AI tool you use: have it read the documents named above before it does anything,
and have it tell you which ones it has read. An agent that starts on the first request without
them works from guesses, and it will not tell you unless you ask.

## Without Claude Code

Tickets and documents need only a text editor and Python 3; the ticket tool needs no packages.
Building and checking the code also needs what [building.md](docs/development/building.md) names under
"What you need".
