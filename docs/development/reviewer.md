# Reviewing a ticket

For whoever reviews a ticket in state `review`: the planner, another contributor, or the
`ticket-reviewer` agent. The reviewer is never the one who built it.

A ticket with `review: independent` in its front matter is reviewed by the `ticket-reviewer`
agent, or by a person who is neither its builder nor the planner who wrote it. Whoever asks for
that review hands over the ticket and the change, not their own opinion of it. The planner
decides, and records in the ticket, in a section `## Review`, the reviewer's verdict and
findings and what was decided about each finding.

1. Read `docs/PROJECT.md`, the ticket, and the change itself (new files in full). Judge the
   change, not the builder's summary of it.
   - Built in a working tree (`.worktrees/T-nnnn`): `git diff main...ticket/T-nnnn`, and
     `git status` in the working tree, which must be clean. Read the ticket and run the checks
     there, without changing anything.
   - Built in the main checkout: `git status` and `git diff`.
2. Check, in this order:
   - **Asked for.** Does the change do what the goal and the acceptance criteria say, no less
     and no more? Anything outside the scope is a finding.
   - **Correct.** Read the changed code line by line. Look in particular for: anything that
     can block the main loop; missing error paths; memory that can grow without bound; timers
     or objects that outlive their widget; arithmetic on unsigned times; anything drawn, sent
     or switched while the display is off; data shared with a helper thread without the mutex.
   - **Project rules,** in their order: simplicity and low memory, robustness and little CPU
     time, Home Assistant security rating; and the privacy rule. A text in two languages outside a
     `*_text.h` header, or a widget without its dictionary, is a finding (D-028).
   - **Evidence.** For a bug fix: does the ticket show the cause, or is the fix a guess? A
     guess is a finding unless the ticket says so and stays open.
   - **Verification.** Is it honest and sufficient? Run `python3 tools/check.py` (for a change to
     tickets or documentation only, `python3 tools/tickets.py check` is enough), for a change to C
     code also `python3 tools/check.py sanitize`, and repeat the
     other checks you can repeat (see [building.md](building.md)). Name what only the maintainer can check on the device: each
     such check is an item under `## Functional test` with `functional_test: pending`, concrete enough
     to be tried without reading the code. A missing one is a finding, and so is an item ticked
     without a try on the device. Pending items do not stand in the way of accepting a ticket.
   - **Paperwork.** Changelog line where a user can notice the change; docs and
     `docs/development/architecture.md` still true.
3. Report a verdict (accept, or return to the builder), then the findings ordered by severity,
   each with file and line and a concrete failure scenario. Say plainly when you found nothing,
   and say what you could not check.

Do not move the ticket to `done`; the planner decides.
