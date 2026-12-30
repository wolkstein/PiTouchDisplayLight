#!/usr/bin/env python3
"""Build tickets and work sessions of this repository.

Tickets are Markdown files in tickets/, sessions are Markdown files in tickets/sessions/.
This tool creates them, moves them between states and checks that they are consistent.
It needs nothing but the Python standard library.  See docs/development/workflow.md.

    tools/tickets.py status                 what a session starts with
    tools/tickets.py check                  verify every ticket and session (used by CI)
    tools/tickets.py list [--state STATE]   overview
    tools/tickets.py next                   tickets that can be started now
    tools/tickets.py show T-0007
    tools/tickets.py new "Title" --type feature --tier standard
    tools/tickets.py new "Title" --quick                  one-line fix: compact ticket, tier small
    tools/tickets.py state T-0007 in_progress [-m "note"] [--who NAME]
    tools/tickets.py log T-0007 "text" [--who NAME]
    tools/tickets.py test T-0007 pending | confirmed [-m "note"] [--who NAME]
    tools/tickets.py test T-0007 tick 1 [3 ...] [-m "note"] [--who NAME]
                                            tick items of the Functional test section by their number
    tools/tickets.py testplan [--title TEXT]  every open functional test as one Markdown document
    tools/tickets.py testplan --github [--keep FILE]
                                            the same as the body of the GitHub issue; FILE is its former body
    tools/tickets.py testplan --from-issue [--dry-run] [--who NAME]
                                            tick in the tickets what is ticked in that issue (GITHUB_TOKEN if set)
    tools/tickets.py start T-0007 [--who NAME]      own branch and working tree for a ticket
    tools/tickets.py finish T-0007 [--who NAME]     stage its squash merge after the review
    tools/tickets.py finish T-0007 --cleanup        remove working tree and branch of a done ticket
    tools/tickets.py abandon T-0007 --yes           drop the work, keep the ticket
    tools/tickets.py list --tests           the functional tests that are still open
    tools/tickets.py session start | end | show
    tools/tickets.py claude-setup           install agents, skills and the status hook into .claude/
    tools/tickets.py claude-setup --check   change nothing: compare .claude/ with tools/claude/
"""
import argparse
import datetime
import re
import shutil
import subprocess
import sys
from pathlib import Path

import tickets_github

ROOT = Path(__file__).resolve().parent.parent
TICKETS = ROOT / "tickets"
SESSIONS = TICKETS / "sessions"
# The working tree of ticket T-nnnn is .worktrees/T-nnnn in the main checkout, on branch ticket/T-nnnn.
WORKTREES = ".worktrees"
# git commands that write a whole tree may be slow, on a Windows drive under WSL for example.
SLOW = 300

TYPES = ("feature", "bug", "chore", "docs", "investigation")
STATES = ("draft", "ready", "in_progress", "blocked", "review", "done", "dropped")
# The functional test: a real test, to a written instruction, on the thing that was made (here mostly
# the real display).  It is tracked independently of the state.
TEST_VALUES = ("none", "pending", "confirmed")
# Who reviews a ticket: the planner (also when the key is absent), or someone who did not write it.
REVIEW_VALUES = ("planner", "independent")
# status says that a round of functional tests is due when more tickets than this wait for one.
TEST_ROUND_DUE = 10
# One item of a checklist: what stands before the box, what is in it, the text.
ITEM = re.compile(r"(\s*[-*+] )\[([ xX]?)\](.*)$")
# How much a ticket may ask its builder to read (bytes of the files named under "context"),
# and which agent builds it.  The budgets keep a ticket inside the context window of that agent
# with room left for the work itself.
TIERS = {
    "small": (60_000, "ticket-builder-small"),
    "standard": (180_000, "ticket-builder"),
    "complex": (450_000, "ticket-builder-complex"),
}
TRANSITIONS = {
    "draft": ("ready", "dropped"),
    "ready": ("in_progress", "draft", "dropped"),
    "in_progress": ("review", "blocked", "ready"),
    "blocked": ("ready", "in_progress", "dropped"),
    "review": ("done", "in_progress"),
    "done": (),
    "dropped": ("draft",),
}
REQUIRED = ("id", "title", "type", "state", "tier", "created", "updated")
LIST_KEYS = ("depends", "context", "commits")
SECTIONS = ("Goal", "Context", "Scope", "Acceptance criteria", "Verification", "Log", "Result")
SESSION_SECTIONS = ("Plan", "Review")
PLACEHOLDER = re.compile(r"^\s*(_.*_|<!--.*-->|TODO.*)?\s*$")

TEMPLATE = """---
id: {id}
title: {title}
type: {type}
state: draft
tier: {tier}
review: planner
created: {today}
updated: {today}
depends: [{depends}]
context: []
commits: []
---

## Goal

_What is to be achieved and why, in a few sentences. The reader has not seen the conversation
this came from._

## Context

_What the builder needs to know: how the affected part works today, decisions already taken,
things that were tried. Name the files to read in `context:` above; they must fit the tier._

## Scope

_What belongs to this ticket, and what explicitly does not._

## Acceptance criteria

- [ ] _An observable result_

## Verification

_How it is checked: commands, what to look at. After the work: what was actually run and what
could not be verified (for example anything that needs the real display)._

## Functional test

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py test {id} pending_

## Log

## Result

"""

SESSION_TEMPLATE = """---
id: {id}
date: {today}
state: open
tickets: []
---

## Plan

_What this session is meant to achieve, and which tickets it works on (also list them in
`tickets:` above)._

## Review

_Filled in at the end: what was done, what was verified and how, what stays open, what was
learned. For each ticket that `session show` lists as blocked: what was missing in the ticket.
Then `tools/tickets.py session end`._

"""

# A quick ticket for a one-line fix: every section holds a short prompt on one line, which the
# check treats as empty, so the ticket is not ready until it is filled in.
QUICK_TEMPLATE = """---
id: {id}
title: {title}
type: {type}
state: draft
tier: small
review: planner
created: {today}
updated: {today}
depends: [{depends}]
context: []
commits: []
---

## Goal

_What to change and why, in one or two lines._

## Context

_How the affected part works today, and the files to read (name them in `context:` above)._

## Scope

Only what the goal says.

## Acceptance criteria

- [ ] {title}

## Verification

_How it is checked; after the work: what was run and what could not be verified._

## Log

## Result

"""


class Doc:
    """A Markdown file with a simple front matter (key: value, lists as [a, b])."""

    def __init__(self, path, text=None):
        self.path = Path(path)
        self.worktree = None  # set when the ticket was read from its working tree
        self.meta = {}
        self.order = []
        self.body = ""
        self.errors = []
        if text is None:
            text = self.path.read_text(encoding="utf-8")
        m = re.match(r"---\n(.*?)\n---\n(.*)", text, re.S)
        if not m:
            self.errors.append("no front matter (the file must start with a --- block)")
            self.body = text
            return
        for n, line in enumerate(m.group(1).splitlines(), 2):
            if not line.strip():
                continue
            km = re.match(r"([a-z_]+):\s*(.*)$", line)
            if not km:
                self.errors.append(f"line {n}: cannot read {line!r}")
                continue
            key, value = km.group(1), km.group(2).strip()
            if key in self.meta:
                self.errors.append(f"line {n}: {key} is given twice")
            if value.startswith("[") and value.endswith("]"):
                value = [v.strip().strip("\"'") for v in value[1:-1].split(",") if v.strip()]
            elif key in LIST_KEYS or key == "tickets":
                self.errors.append(f"line {n}: {key} must be a list in brackets, like [a, b]")
                value = []
            else:
                value = value.strip("\"'")
            self.meta[key] = value
            self.order.append(key)
        self.body = m.group(2)

    def sections(self):
        out, name = {}, None
        for line in self.body.splitlines():
            m = re.match(r"## (.+?)\s*$", line)
            if m:
                name = m.group(1)
                out[name] = []
            elif name is not None:
                out[name].append(line)
        return {k: "\n".join(v).strip() for k, v in out.items()}

    def save(self):
        lines = []
        for key in self.order:
            v = self.meta[key]
            lines.append(f"{key}: [{', '.join(v)}]" if isinstance(v, list) else f"{key}: {v}")
        self.path.write_text("---\n" + "\n".join(lines) + "\n---\n" + self.body, encoding="utf-8")

    def set(self, key, value):
        if key not in self.meta:
            self.order.append(key)
        self.meta[key] = value

    def append_to_section(self, name, text):
        pattern = re.compile(rf"(## {re.escape(name)}[ \t]*\n)(.*?)(?=\n## |\Z)", re.S)
        m = pattern.search(self.body)
        if not m:
            raise SystemExit(f"{self.path.name}: section '{name}' is missing")
        content = m.group(2).strip("\n")
        content = (content + "\n" if content else "") + text
        self.body = self.body[: m.start(2)] + "\n" + content + "\n" + self.body[m.end(2):]


def without_placeholders(text):
    """The lines of a section without placeholders that run over several lines.

    A placeholder such as `_first line` / `second line._` starts with an underscore at the start
    of a line and ends with one at the end of a later line, with no blank line in between. Such a
    block is removed; a single line is left to PLACEHOLDER.
    """
    lines = text.splitlines()
    out, i = [], 0
    while i < len(lines):
        if lines[i].startswith("_"):
            end = None
            for j in range(i, len(lines)):
                if not lines[j].strip():
                    break
                if lines[j].rstrip().endswith("_") and (j > i or len(lines[j].strip()) > 1):
                    end = j
                    break
            if end is not None and end > i:
                i = end + 1
                continue
        out.append(lines[i])
        i += 1
    return out


def filled(text):
    """True when a section holds more than the template's placeholder."""
    return any(not PLACEHOLDER.match(line) for line in without_placeholders(text))


def test_items(text):
    """The checklist of a Functional test section as (ticked, text); indented lines continue an item."""
    items, open_item = [], False
    for line in text.splitlines():
        m = ITEM.match(line)
        if m:
            items.append([m.group(2) in ("x", "X"), m.group(3).strip()])
            open_item = True
        elif open_item and line[:1].isspace() and line.strip():
            items[-1][1] += " " + line.strip()
        else:
            open_item = False
    return items


def tick_items(body, numbers):
    """The body with these items of the Functional test section ticked, counted from 1 as test_items does."""
    lines, section, n = body.split("\n"), None, 0
    for i, line in enumerate(lines):
        header = re.match(r"## (.+?)\s*$", line)
        if header:
            section = header.group(1)
        elif section == "Functional test" and (m := ITEM.match(line)):
            n += 1
            if n in numbers:
                lines[i] = f"{m.group(1)}[x]{m.group(3)}"
    return "\n".join(lines)


def git(*args, root=ROOT, timeout=30):
    try:
        r = subprocess.run(["git", "-C", str(root), *args], capture_output=True, encoding="utf-8", errors="replace",
                           timeout=timeout)
    except (OSError, subprocess.TimeoutExpired):
        return None
    return r


def load_tickets():
    return sorted((Doc(p) for p in TICKETS.glob("T-*.md")), key=lambda d: d.path.name)


def worktrees():
    """(main checkout, {ticket id: its working tree}) as git knows them; (None, {}) without git."""
    r = git("worktree", "list", "--porcelain")
    if r is None or r.returncode != 0:
        return None, {}
    paths = [Path(line[len("worktree "):]).resolve() for line in r.stdout.splitlines() if line.startswith("worktree ")]
    if not paths:
        return None, {}
    main = paths[0]
    return main, {p.name: p for p in paths[1:] if p.parent == main / WORKTREES and re.fullmatch(r"T-\d{4}", p.name)}


def ticket_file(root, tid):
    return next(iter(sorted((root / "tickets").glob(f"{tid}-*.md"))), None)


def holding_tree(tid, main, trees):
    """The working tree that holds the ticket, or None when the main checkout does.

    The working tree holds it only while the ticket in the main checkout says in_progress.
    """
    tree = trees.get(tid)
    if tree is None:
        return None
    in_main = ticket_file(main, tid)
    if in_main is None or Doc(in_main).meta.get("state") != "in_progress" or ticket_file(tree, tid) is None:
        return None
    return tree


def load_view():
    """The tickets as they stand: each read from the working tree that holds it, if one does."""
    main, trees = worktrees()
    view = []
    for t in load_tickets():
        tid = t.meta.get("id")
        tree = holding_tree(tid, main, trees)
        if tree:
            t = Doc(ticket_file(tree, tid))
            t.worktree = tree
        view.append(t)
    return view


def refuse_if_held(t):
    """state, log and device change a ticket only where it is held."""
    tid = t.meta.get("id")
    tree = holding_tree(tid, *worktrees())
    if tree and tree != ROOT.resolve():
        raise SystemExit(f"{tid} is held by its working tree. Change it there (and commit it there):\n  {tree}")


def load_sessions():
    return sorted((Doc(p) for p in SESSIONS.glob("S-*.md")), key=lambda d: d.path.name)


def is_date(s):
    try:
        datetime.date.fromisoformat(s)
        return True
    except (TypeError, ValueError):
        return False


def check_ticket(t, by_id, have_git):
    e = list(t.errors)
    m = t.meta
    tid = m.get("id", "")
    for key in REQUIRED:
        if not m.get(key):
            e.append(f"{key} is missing")
    for key in LIST_KEYS:
        if not isinstance(m.get(key, []), list):
            e.append(f"{key} must be a list")
    if not re.fullmatch(r"T-\d{4}", tid or ""):
        e.append("id must look like T-0001")
    elif not re.fullmatch(rf"{tid}-[a-z0-9]+(-[a-z0-9]+)*\.md", t.path.name):
        e.append(f"the file name must be {tid}-short-slug.md (lower case, digits, hyphens)")
    if m.get("type") and m["type"] not in TYPES:
        e.append(f"type must be one of {', '.join(TYPES)}")
    state = m.get("state")
    if state and state not in STATES:
        e.append(f"state must be one of {', '.join(STATES)}")
    tier = m.get("tier")
    if tier and tier not in TIERS:
        e.append(f"tier must be one of {', '.join(TIERS)}")
    for key in ("created", "updated"):
        if m.get(key) and not is_date(m[key]):
            e.append(f"{key} must be a date like 2026-12-28")
    if len(m.get("title", "")) > 90:
        e.append("title is longer than 90 characters")
    sec = t.sections()
    for name in SECTIONS:
        if name not in sec:
            e.append(f"section '## {name}' is missing")
    if e or state not in STATES:
        return e

    boxes = re.findall(r"^- \[([ xX])\] ", sec["Acceptance criteria"], re.M)
    open_work = state in ("ready", "in_progress", "blocked", "review")
    if state != "draft":
        if not filled(sec["Goal"]):
            e.append(f"a {state} ticket needs a goal")
        if not boxes or not filled(re.sub(r"^- \[[ xX]\] ", "", sec["Acceptance criteria"], flags=re.M)):
            e.append(f"a {state} ticket needs acceptance criteria as a checklist (- [ ] ...)")
    if open_work:
        if not filled(sec["Context"]):
            e.append(f"a {state} ticket needs its context written down")
        if not filled(sec["Scope"]):
            e.append(f"a {state} ticket needs its scope written down")
        ctx = m.get("context", [])
        if not ctx:
            e.append(f"a {state} ticket must name the files to read under context")
        size = 0
        for c in ctx:
            p = ROOT / c.split("#")[0]
            if not p.is_file():
                e.append(f"context file {c} does not exist")
            else:
                size += p.stat().st_size
        budget = TIERS[tier][0]
        if size > budget:
            e.append(f"context is {size // 1000} kB, more than the {budget // 1000} kB a {tier} ticket may ask its builder "
                     f"to read: split the ticket, name fewer files or raise the tier")
    # The names before T-0059; a ticket from an older branch must not lose its open tests unnoticed.
    if "device_check" in m:
        e.append("'device_check' is an old name: the front matter key is now 'functional_test'")
    if re.search(r"^## Device check[ \t]*$", t.body, re.M):
        e.append("'## Device check' is an old name: the section is now '## Functional test'")
    test = m.get("functional_test", "none")
    if test not in TEST_VALUES:
        e.append(f"functional_test must be one of {', '.join(TEST_VALUES)}")
    elif test != "none":
        text = sec.get("Functional test", "")
        items = test_items(text)
        if len(re.findall(r"^## Functional test[ \t]*$", t.body, re.M)) > 1:
            e.append("there is more than one '## Functional test' section")
        if not items or not all(filled(item) for _, item in items):
            e.append(f"functional_test {test} needs a '## Functional test' section with what to try as a checklist (- [ ] ...)")
        if re.search(r"^[-*+] (?!\[[ xX]?\])", text, re.M):
            e.append("every point under '## Functional test' needs a checkbox (- [ ] ...)")
        if test == "confirmed" and not all(ticked for ticked, _ in items):
            e.append("functional_test is confirmed although items of the Functional test section are unticked")
    log_entries = [line for line in sec["Log"].splitlines() if line.startswith("- ")]
    for line in log_entries:
        if not re.match(r"- \d{4}-\d{2}-\d{2} [^:]+: \S", line):
            e.append(f"log entries look like '- 2026-12-28 name: text', not {line[:50]!r}")
    if state == "blocked" and not (log_entries and "BLOCKED:" in log_entries[-1]):
        e.append("a blocked ticket needs a last log entry that says 'BLOCKED: ...' and what is needed to go on")
    if state in ("review", "done") and not filled(sec["Verification"]):
        e.append(f"a ticket in {state} must say how it was verified, and what could not be verified")
    if state == "done":
        if any(b == " " for b in boxes):
            e.append("a done ticket has all acceptance criteria ticked (move what was left out to a new ticket)")
        if not filled(sec["Result"]):
            e.append("a done ticket needs a result")
        if not m.get("commits"):
            e.append("a done ticket names its commits")
    review = m.get("review", "planner")
    if review not in REVIEW_VALUES:
        e.append(f"review must be one of {', '.join(REVIEW_VALUES)}")
    elif review == "independent" and state == "done" and not filled(sec.get("Review", "")):
        e.append("a done ticket with review: independent needs a '## Review' section: the reviewer's verdict and "
                 "findings, and what the planner decided about each")
    if state == "dropped" and not filled(sec["Result"]):
        e.append("a dropped ticket says under Result why it was dropped")
    for c in m.get("commits", []):
        if not re.fullmatch(r"[0-9a-f]{7,40}", c):
            e.append(f"commit {c!r} is not a commit id")
        elif have_git:
            r = git("cat-file", "-e", c + "^{commit}")
            if r is not None and r.returncode != 0:
                e.append(f"commit {c} is not in this repository")
    for d in m.get("depends", []):
        if d not in by_id:
            e.append(f"depends on {d}, which does not exist")
        elif d == tid:
            e.append("depends on itself")
        elif state in ("in_progress", "review", "done") and by_id[d].meta.get("state") not in ("done", "dropped"):
            e.append(f"is {state} although {d}, which it depends on, is {by_id[d].meta.get('state')}")
    return e


def find_cycles(by_id):
    errors, state = [], {}

    def visit(tid, trail):
        if state.get(tid) == 2:
            return
        if state.get(tid) == 1:
            errors.append("dependency cycle: " + " -> ".join(trail[trail.index(tid):] + [tid]))
            return
        state[tid] = 1
        for d in by_id[tid].meta.get("depends", []):
            if d in by_id:
                visit(d, trail + [tid])
        state[tid] = 2

    for tid in by_id:
        visit(tid, [])
    return errors


def check_session(s, by_id):
    e = list(s.errors)
    m = s.meta
    sid = m.get("id", "")
    if not re.fullmatch(r"S-\d{4}-\d{2}-\d{2}-\d+", sid):
        e.append("id must look like S-2026-12-28-1")
    elif s.path.name != sid + ".md":
        e.append(f"the file name must be {sid}.md")
    if not is_date(m.get("date")):
        e.append("date must be a date like 2026-12-28")
    if m.get("state") not in ("open", "closed"):
        e.append("state must be open or closed")
    if not isinstance(m.get("tickets", []), list):
        e.append("tickets must be a list")
    else:
        for t in m.get("tickets", []):
            if t not in by_id:
                e.append(f"names ticket {t}, which does not exist")
    sec = s.sections()
    for name in SESSION_SECTIONS:
        if name not in sec:
            e.append(f"section '## {name}' is missing")
    if not e and m["state"] == "closed":
        if not filled(sec["Plan"]):
            e.append("a closed session has a plan")
        if not filled(sec["Review"]):
            e.append("a closed session has a review")
    return e


def run_check():
    """Returns a list of (file name, message)."""
    problems = []
    tickets = load_tickets()
    by_id = {}
    for t in tickets:
        tid = t.meta.get("id")
        if tid in by_id:
            problems.append((t.path.name, f"id {tid} is also used by {by_id[tid].path.name}"))
        elif tid:
            by_id[tid] = t
    r = git("rev-parse", "--is-shallow-repository")
    have_git = r is not None and r.returncode == 0 and r.stdout.strip() == "false"
    for t in tickets:
        problems += [(t.path.name, msg) for msg in check_ticket(t, by_id, have_git)]
    problems += [("tickets", msg) for msg in find_cycles(by_id)]
    sessions = load_sessions()
    for s in sessions:
        problems += [("sessions/" + s.path.name, msg) for msg in check_session(s, by_id)]
    still_open = [s.path.name for s in sessions if s.meta.get("state") == "open"]
    if len(still_open) > 1:
        problems.append(("sessions", "more than one session is open: " + ", ".join(still_open)))
    return problems, tickets, sessions, have_git


def find(tickets, tid):
    for t in tickets:
        if t.meta.get("id") == tid.upper():
            return t
    raise SystemExit(f"There is no ticket {tid}")


def today():
    return datetime.date.today().isoformat()


def default_who():
    r = git("config", "user.name")
    return (r.stdout.strip() if r and r.returncode == 0 else "") or "unknown"


def tree_mark(t):
    return f"  [working tree {WORKTREES}/{t.worktree.name}]" if t.worktree else ""


def review_mark(t):
    """Marks a ticket that waits for a review by someone who did not write it."""
    waits = t.meta.get("state") == "review" and t.meta.get("review") == "independent"
    return "  [independent review: ticket-reviewer]" if waits else ""


def table(tickets):
    for t in tickets:
        m = t.meta
        print(f"{m.get('id', '?'):7} {m.get('state', '?'):12} {m.get('tier', '?'):9} {m.get('type', '?'):14} {m.get('title', '')}"
              + review_mark(t) + tree_mark(t))


def waiting_for_test(tickets):
    return [t for t in tickets if t.meta.get("functional_test") == "pending"]


def cmd_check(args):
    problems, tickets, sessions, have_git = run_check()
    for name, msg in problems:
        print(f"{name}: {msg}")
    if not have_git:
        print("note: no full git history here, commit ids were not checked")
    print(f"{len(tickets)} ticket(s), {len(sessions)} session(s), {len(problems)} problem(s)")
    return 1 if problems else 0


def cmd_list(args):
    tickets = load_view()
    if args.state:
        tickets = [t for t in tickets if t.meta.get("state") == args.state]
    if args.tests:
        # Mostly done tickets wait for their test, so do not hide them here.
        for t in waiting_for_test(tickets):
            table([t])
            items = test_items(t.sections().get("Functional test", ""))
            for ticked, item in items:
                if not ticked:
                    print(f"        - [ ] {item}")
            if items and all(ticked for ticked, _ in items):
                print(f"        all items ticked: tools/tickets.py test {t.meta.get('id')} confirmed")
        return 0
    if not args.state and not args.all:
        tickets = [t for t in tickets if t.meta.get("state") not in ("done", "dropped")]
    table(tickets)
    return 0


def open_tests():
    """What waits for its test: [(id, title, [(number, text)])] with the open items, newest ticket first,
    and the ids of the tickets whose items are all ticked."""
    plan, all_ticked = [], []
    for t in sorted(waiting_for_test(load_view()), key=lambda d: d.meta.get("id", ""), reverse=True):
        tid = t.meta.get("id", "?")
        items = test_items(t.sections().get("Functional test", ""))
        todo = [(n, text) for n, (ticked, text) in enumerate(items, 1) if not ticked]
        if todo:
            plan.append((tid, t.meta.get("title", ""), todo))
        else:
            all_ticked.append(tid)
    return plan, all_ticked


def cmd_testplan(args):
    """Prints the open functional tests; nothing is stored, results are recorded in the tickets."""
    if args.keep and not args.github:
        raise SystemExit("--keep belongs to --github")
    if (args.dry_run or args.who) and not args.from_issue:
        raise SystemExit("--dry-run and --who belong to --from-issue")
    if args.from_issue:
        return tickets_github.from_issue(sys.modules[__name__], args)
    if args.github:
        try:
            former = Path(args.keep).read_text(encoding="utf-8", errors="replace") if args.keep else ""
        except OSError as e:
            raise SystemExit(f"--keep: {args.keep} cannot be read: {e.strerror}")
        print(tickets_github.body(sys.modules[__name__], former))
        return 0
    print(f"# {args.title or 'Functional test round, ' + today()}")
    plan, all_ticked = open_tests()
    for tid, title, todo in plan:
        print(f"\n## {tid}: {title}\n")
        for n, text in todo:
            print(f"- [ ] {n}. {text}")
    last = f"{len(plan)} ticket(s) with {sum(len(todo) for _, _, todo in plan)} open item(s)."
    if all_ticked:
        last += f" All items ticked, still to be confirmed: {', '.join(all_ticked)}."
    print("\n" + last)
    return 0


def open_dependencies(t, by_id):
    """The dependencies that are not finished in the main checkout."""
    return [d for d in t.meta.get("depends", [])
            if by_id.get(d) is None or by_id[d].worktree or by_id[d].meta.get("state") not in ("done", "dropped")]


def startable(tickets):
    by_id = {t.meta.get("id"): t for t in tickets}
    return [t for t in tickets if t.meta.get("state") == "ready" and not t.worktree and not open_dependencies(t, by_id)]


def cmd_next(args):
    for t in startable(load_view()):
        m = t.meta
        print(f"{m['id']}  {m['tier']:9} -> {TIERS.get(m['tier'], (0, '?'))[1]:22} {m['title']}")
    return 0


def cmd_show(args):
    t = find(load_view(), args.id)
    if t.worktree:
        print(f"(read from the working tree {t.worktree})")
    print(t.path.read_text(encoding="utf-8"))
    return 0


def cmd_new(args):
    TICKETS.mkdir(exist_ok=True)
    if args.quick and args.tier not in (None, "small"):
        raise SystemExit("--quick makes a small ticket; drop --tier or use --tier small")
    tier = args.tier or ("small" if args.quick else "standard")
    numbers = [int(m.group(1)) for p in TICKETS.glob("T-*.md") if (m := re.match(r"T-(\d{4})", p.name))]
    tid = f"T-{max(numbers, default=0) + 1:04d}"
    slug = re.sub(r"[^a-z0-9]+", "-", args.title.lower()).strip("-")[:48].strip("-") or "ticket"
    path = TICKETS / f"{tid}-{slug}.md"
    template = QUICK_TEMPLATE if args.quick else TEMPLATE
    path.write_text(template.format(id=tid, title=args.title, type=args.type, tier=tier, today=today(),
                                    depends=", ".join(d.upper() for d in args.depends)), encoding="utf-8")
    print(path.relative_to(ROOT))
    return 0


def cmd_state(args):
    tickets = load_tickets()
    t = find(tickets, args.id)
    refuse_if_held(t)
    old = t.meta.get("state")
    if args.state not in TRANSITIONS.get(old, ()):
        allowed = ", ".join(TRANSITIONS.get(old, ())) or "nothing: open a new ticket instead"
        raise SystemExit(f"{t.meta['id']} is {old}; from there it can go to: {allowed}")
    before = t.path.read_text(encoding="utf-8")
    note = args.message or ""
    if args.state == "blocked" and "BLOCKED:" not in note:
        if not note:
            raise SystemExit("Say what blocks the ticket and what is needed to go on: -m \"...\"")
        note = "BLOCKED: " + note
    t.set("state", args.state)
    t.set("updated", today())
    t.append_to_section("Log", f"- {today()} {args.who or default_who()}: {old} -> {args.state}" + (f". {note}" if note and args.state != "blocked" else f". {note}" if note else ""))
    if not save_if_valid(t, before, f"become {args.state}"):
        return 1
    print(f"{t.meta['id']}: {old} -> {args.state}")
    return 0


def save_if_valid(t, before, what):
    """Saves a changed ticket; restores the text 'before' and says why when the check refuses it."""
    t.save()
    by_id = {x.meta.get("id"): x for x in load_tickets()}
    r = git("rev-parse", "--is-shallow-repository")
    errors = check_ticket(Doc(t.path), by_id, r is not None and r.returncode == 0 and r.stdout.strip() == "false")
    if errors:
        t.path.write_text(before, encoding="utf-8")
        print(f"{t.meta['id']} cannot {what} yet:")
        for msg in errors:
            print("  " + msg)
        return False
    return True


def carried_block_reason(t):
    """For a blocked ticket: the reason to repeat in a new log entry, so that its last entry says BLOCKED."""
    if t.meta.get("state") != "blocked":
        return ""
    reasons = [line for line in t.sections().get("Log", "").splitlines() if "BLOCKED:" in line]
    return (". Still BLOCKED:" + reasons[-1].rsplit("BLOCKED:", 1)[1]) if reasons else ""


def cmd_tick(args, t):
    tid = t.meta.get("id")
    items = test_items(t.sections().get("Functional test", ""))
    if not args.numbers:
        raise SystemExit(f"Say which items: tools/tickets.py test {tid} tick 1 [2 ...]")
    for n in args.numbers:
        if not 1 <= n <= len(items):
            have = f"its items are 1 to {len(items)}" if items else "it has no items"
            raise SystemExit(f"{tid} has no functional test item {n}: {have}. Nothing was changed.")
        if items[n - 1][0]:
            raise SystemExit(f"Item {n} of {tid} is already ticked. Nothing was changed.")
    if len(set(args.numbers)) < len(args.numbers):
        raise SystemExit("A number is given twice. Nothing was changed.")
    if t.meta.get("functional_test") != "pending":
        raise SystemExit(f"{tid} does not wait for a functional test. First: tools/tickets.py test {tid} pending")
    before = t.path.read_text(encoding="utf-8")
    note = " ".join((args.message or "").split())
    numbers = ", ".join(str(n) for n in sorted(args.numbers))
    entry = f"- {today()} {args.who or default_who()}: functional test, ticked item(s) {numbers}" + (f". {note}" if note else "")
    entry += carried_block_reason(t)
    t.body = tick_items(t.body, set(args.numbers))
    t.set("updated", today())
    t.append_to_section("Log", entry)
    if not save_if_valid(t, before, "have these items ticked"):
        return 1
    print(f"{tid}: ticked item(s) {numbers}")
    if all(ticked for ticked, _ in test_items(t.sections().get("Functional test", ""))):
        print(f"All items are ticked. Now: tools/tickets.py test {tid} confirmed")
    return 0


def cmd_test(args):
    t = find(load_tickets(), args.id)
    refuse_if_held(t)
    if args.value == "tick":
        return cmd_tick(args, t)
    if args.numbers:
        raise SystemExit(f"Item numbers belong to tick: tools/tickets.py test {t.meta.get('id')} tick 1 [2 ...]")
    old = t.meta.get("functional_test", "none")
    before = t.path.read_text(encoding="utf-8")
    note = " ".join((args.message or "").split())
    entry = f"- {today()} {args.who or default_who()}: functional test {old} -> {args.value}" + (f". {note}" if note else "")
    entry += carried_block_reason(t)
    t.set("functional_test", args.value)
    t.set("updated", today())
    t.append_to_section("Log", entry)
    if not save_if_valid(t, before, f"get functional_test {args.value}"):
        return 1
    print(f"{t.meta['id']}: functional test {old} -> {args.value}")
    return 0


def cmd_log(args):
    tickets = load_tickets()
    t = find(tickets, args.id)
    refuse_if_held(t)
    before = t.path.read_text(encoding="utf-8")
    text = " ".join(args.text.split())
    t.set("updated", today())
    t.append_to_section("Log", f"- {today()} {args.who or default_who()}: {text}{carried_block_reason(t)}")
    if not save_if_valid(t, before, "take this log entry"):
        return 1
    print(f"{t.meta['id']}: log entry added")
    return 0


def blocked_since(tickets, since):
    """Tickets that were set to blocked on or after the date 'since', with the latest BLOCKED: text of their log."""
    found = []
    for t in tickets:
        lines = [line for line in t.sections().get("Log", "").splitlines() if line.startswith("- ")]
        dated = [(m.group(1), line) for line in lines if (m := re.match(r"- (\d{4}-\d{2}-\d{2}) ", line))]
        if not any(day >= since and "-> blocked" in line for day, line in dated):
            continue
        reasons = [line.rsplit("BLOCKED:", 1)[1].strip() for day, line in dated if day >= since and "BLOCKED:" in line]
        found.append((t, reasons[-1] if reasons else "(no BLOCKED: text in the log)"))
    return found


def print_blocked_since(s, tickets):
    since = s.meta.get("date", "")
    found = blocked_since(tickets, since)
    if not found:
        print(f"No ticket was blocked since {since} (session {s.meta.get('id')}).")
        return
    print(f"Tickets blocked since {since} (session {s.meta.get('id')}): what was missing in each ticket?")
    for t, reason in found:
        print(f"  {t.meta.get('id')} [{t.meta.get('state')}] {t.meta.get('title', '')}")
        print(f"      {reason}")


def open_session(sessions):
    for s in sessions:
        if s.meta.get("state") == "open":
            return s
    return None


def dirty_files():
    r = git("status", "--porcelain", "--", ".", ":!tickets")
    if r is None or r.returncode != 0:
        return None
    return [line for line in r.stdout.splitlines() if line.strip()]


def cmd_status(args):
    print("New session? Read docs/PROJECT.md and docs/development/workflow.md before you answer, "
          "and say that you did (CLAUDE.md, \"Every session\").")
    problems, _, sessions, _ = run_check()
    tickets = load_view()
    s = open_session(sessions)
    if s:
        if s.meta.get("date") != today():
            print(f"!! Session {s.meta['id']} from {s.meta.get('date')} was left without a review.")
            print("   Do the review first: fill in '## Review' in " + str(s.path.relative_to(ROOT)) + ", then: tools/tickets.py session end")
        else:
            print(f"Session {s.meta['id']} is open.")
    else:
        print("No session is open. Start one with: tools/tickets.py session start")
    counts = {st: sum(1 for t in tickets if t.meta.get("state") == st) for st in STATES}
    print("Tickets: " + ", ".join(f"{n} {st}" for st, n in counts.items() if n))
    for label, state in (("In progress", "in_progress"), ("Waiting for review", "review"), ("Blocked", "blocked")):
        sel = [t for t in tickets if t.meta.get("state") == state]
        if sel:
            print(label + ":")
            table(sel)
    sel = waiting_for_test(tickets)
    if sel:
        print("Waiting for a functional test (what to try: tools/tickets.py list --tests):")
        table(sel)
    if len(sel) > TEST_ROUND_DUE:
        print(f"A round of functional tests is due ({len(sel)} tickets wait): tools/tickets.py testplan")
    can = startable(tickets)
    if can:
        print("Can be started:")
        table(can)
    d = dirty_files()
    if d:
        print(f"Uncommitted changes outside tickets/: {len(d)} file(s)")
    if problems:
        print(f"!! tools/tickets.py check reports {len(problems)} problem(s)")
    return 0


def cmd_session(args):
    problems, _, sessions, _ = run_check()
    tickets = load_view()
    s = open_session(sessions)
    if args.action == "show":
        if not s:
            print("No session is open.")
            return 0
        print(s.path.read_text(encoding="utf-8"))
        print_blocked_since(s, tickets)
        return 0
    if args.action == "start":
        if s:
            print(f"Session {s.meta['id']} from {s.meta.get('date')} is still open.")
            print("End it first, with its review: tools/tickets.py session end")
            return 1
        SESSIONS.mkdir(parents=True, exist_ok=True)
        n = 1 + sum(1 for x in sessions if x.meta.get("date") == today())
        sid = f"S-{today()}-{n}"
        path = SESSIONS / f"{sid}.md"
        path.write_text(SESSION_TEMPLATE.format(id=sid, today=today()), encoding="utf-8")
        print(f"Started {sid}: write the plan into {path.relative_to(ROOT)}")
        return cmd_status(args)
    # end
    if not s:
        print("No session is open.")
        return 1
    print_blocked_since(s, tickets)
    errors = []
    sec = s.sections()
    if not filled(sec.get("Plan", "")):
        errors.append("the plan is empty")
    if not filled(sec.get("Review", "")):
        errors.append("the review is empty")
    working = [t.meta["id"] for t in tickets if t.meta.get("state") == "in_progress"]
    if working:
        errors.append("still in progress: " + ", ".join(working) + " (move each to review, blocked or back to ready, with a note)")
    d = dirty_files()
    if d:
        errors.append(f"{len(d)} uncommitted change(s) outside tickets/: commit them or put them aside")
    if problems:
        errors.append(f"tools/tickets.py check reports {len(problems)} problem(s)")
    if errors:
        print(f"Session {s.meta['id']} cannot be closed yet:")
        for msg in errors:
            print("  " + msg)
        return 1
    s.set("state", "closed")
    s.save()
    print(f"Session {s.meta['id']} is closed. Commit tickets/ to finish.")
    return 0


def require_main():
    """The ticket working trees; stops unless this is the main checkout."""
    main, trees = worktrees()
    if main is None:
        raise SystemExit("This needs a git repository.")
    if main != ROOT.resolve():
        raise SystemExit(f"Run this in the main checkout: {main}")
    return trees


def git_out(*args, **kwargs):
    """The output of a git command that has to succeed."""
    r = git(*args, **kwargs)
    if r is None or r.returncode != 0:
        why = (r.stderr or r.stdout).strip() if r else "git did not run or took too long"
        raise SystemExit(f"git {' '.join(args)} failed: {why}")
    return r.stdout.strip()


def has_branch(branch):
    r = git("rev-parse", "--verify", "--quiet", f"refs/heads/{branch}")
    return r is not None and r.returncode == 0


def uncommitted(*args, **kwargs):
    """The lines of git status; empty when everything is committed."""
    return git_out("status", "--porcelain", *args, **kwargs)


def cmd_start(args):
    require_main()
    tickets = load_view()
    t = find(tickets, args.id)
    tid, state = t.meta["id"], t.meta.get("state")
    branch, tree = f"ticket/{tid}", ROOT / WORKTREES / tid
    if state != "ready" or t.worktree:
        raise SystemExit(f"{tid} is {state}; only a ready ticket can be started")
    waiting = open_dependencies(t, {x.meta.get("id"): x for x in tickets})
    if waiting:
        raise SystemExit(f"{tid} waits for {', '.join(waiting)}")
    rel = t.path.relative_to(ROOT).as_posix()
    if uncommitted("--", rel):
        raise SystemExit(f"Commit {rel} first: the working tree starts from what is committed")
    if has_branch(branch) or tree.exists():
        raise SystemExit(f"Branch {branch} or directory {tree} already exists")
    before = t.path.read_text(encoding="utf-8")
    t.set("state", "in_progress")
    t.set("updated", today())
    t.append_to_section("Log", f"- {today()} {args.who or default_who()}: ready -> in_progress. Branch {branch}")
    if not save_if_valid(t, before, "be started"):
        return 1
    r = git("commit", "-q", "-m", f"Start {tid}", "--", rel)
    if r is None or r.returncode != 0:
        t.path.write_text(before, encoding="utf-8")
        git("reset", "-q", "--", rel)
        raise SystemExit(f"{tid} was not started, the commit failed: {(r.stderr or r.stdout).strip() if r else 'no git'}")
    r = git("worktree", "add", "-q", "-b", branch, str(tree), "HEAD", timeout=SLOW)
    if r is None or r.returncode != 0:
        raise SystemExit(f"The working tree could not be made: {r.stderr.strip() if r else 'git took too long'}\n"
                         f"'Start {tid}' is committed; undo it with: tools/tickets.py state {tid} ready, and commit the ticket")
    print(f"{tid}: started on branch {branch}. Build in this working tree and commit there:\n  {tree}")
    return 0


def cmd_finish(args):
    trees = require_main()
    t = find(load_tickets(), args.id)
    tid, state = t.meta["id"], t.meta.get("state")
    branch, rel = f"ticket/{tid}", t.path.relative_to(ROOT).as_posix()
    if not has_branch(branch):
        raise SystemExit(f"{tid} has no branch {branch}")
    tree = trees.get(tid)
    if tree is None and (ROOT / WORKTREES / tid).exists():
        raise SystemExit(f"{ROOT / WORKTREES / tid} exists but git does not know it as a working tree: look at it first")
    if args.cleanup:
        return cleanup(t, branch, tree)
    if state != "in_progress":
        raise SystemExit(f"{tid} is {state} in the main checkout, so it was finished already. "
                         f"After the two commits: tools/tickets.py finish {tid} --cleanup")
    if tree and tree.is_dir():
        left = uncommitted(root=tree)
        if left:
            raise SystemExit(f"The working tree {tree} has uncommitted changes, commit them there first:\n{left}")
    sha = git_out("rev-parse", f"refs/heads/{branch}")
    on_branch = Doc(t.path, git_out("show", f"{sha}:{rel}")).meta.get("state")
    if on_branch != "review":
        raise SystemExit(f"{tid} is {on_branch} on {branch}; it can be finished when it is committed there as review")
    staged = git_out("diff", "--cached", "--name-only")
    if staged:
        raise SystemExit(f"Commit or unstage this first, it would become part of the ticket's commit:\n{staged}")
    r = git("merge", "--squash", "--ff", branch, timeout=SLOW)
    if r is None or r.returncode != 0:
        conflicts = git_out("diff", "--name-only", "--diff-filter=U")
        git_out("reset", "--merge", timeout=SLOW)
        if conflicts:
            raise SystemExit(f"{branch} conflicts with the main checkout; nothing was changed. Conflicting files:\n{conflicts}\n"
                             f"Merge the current branch into {branch} in its working tree, commit, then finish again.")
        raise SystemExit(f"The merge failed, nothing was changed: {(r.stderr or r.stdout).strip() if r else 'git took too long'}")
    merged = Doc(t.path)
    merged.set("updated", today())
    merged.append_to_section("Log", f"- {today()} {args.who or default_who()}: finished {branch} at {sha}")
    merged.save()
    git_out("add", "--", rel)
    print(f"""{tid}: the changes of {branch} are staged. Next, in this checkout:
  1. git commit            the change and the ticket, "... ({tid})"
  2. record that commit's id under commits:, write the Result, then: tools/tickets.py state {tid} done
  3. git commit            the ticket, "{tid} done"
  4. tools/tickets.py finish {tid} --cleanup
To send it back to the builder instead (only before step 1): git reset --merge""")
    return 0


def cleanup(t, branch, tree):
    tid = t.meta["id"]
    rel = t.path.relative_to(ROOT).as_posix()
    if t.meta.get("state") != "done" or uncommitted("--", rel):
        raise SystemExit(f"{tid} is not done and committed in the main checkout; nothing was removed")
    found = re.findall(rf"finished {branch} at ([0-9a-f]{{40,64}})", t.sections().get("Log", ""))
    if not found:
        raise SystemExit(f"The log of {tid} does not say which commit of {branch} was finished; nothing was removed")
    tips = [git_out("rev-parse", f"refs/heads/{branch}")]
    if tree and tree.is_dir():
        tips.append(git_out("rev-parse", "HEAD", root=tree))
        left = uncommitted(root=tree)
        if left:
            raise SystemExit(f"The working tree {tree} has uncommitted changes; nothing was removed:\n{left}")
    for tip in tips:
        if tip != found[-1]:
            raise SystemExit(f"{branch} or its working tree moved on after finish (finished {found[-1][:9]}, now {tip[:9]}). "
                             f"Nothing was removed; look at: git log {found[-1][:9]}..{tip[:9]}")
    if tree:
        git_out("worktree", "remove", str(tree), timeout=SLOW)
    git_out("branch", "-D", branch)
    print(f"{tid}: working tree and branch {branch} removed")
    return 0


def cmd_abandon(args):
    trees = require_main()
    t = find(load_tickets(), args.id)
    tid, state = t.meta["id"], t.meta.get("state")
    branch, rel = f"ticket/{tid}", t.path.relative_to(ROOT).as_posix()
    tree = trees.get(tid)
    if not tree and not has_branch(branch):
        raise SystemExit(f"{tid} has no working tree and no branch")
    if state != "in_progress":
        raise SystemExit(f"{tid} is {state} in the main checkout: its work was finished. Discard a staged squash with "
                         f"git reset --merge, or remove a done ticket's tree with: tools/tickets.py finish {tid} --cleanup")
    if uncommitted("--", rel):
        raise SystemExit(f"{rel} has uncommitted changes in the main checkout, which would be overwritten")
    in_tree = ticket_file(tree, tid) if tree else None
    text = in_tree.read_text(encoding="utf-8") if in_tree else git_out("show", f"{branch}:{rel}") + "\n"
    if not args.yes:
        print(f"This removes the working tree and branch of {tid}, with all work in them. Lost would be:")
        if has_branch(branch):
            print(git_out("log", "--oneline", f"HEAD..{branch}") or "  no commits")
        if tree and tree.is_dir():
            print(uncommitted(root=tree) or "  no uncommitted changes")
        print(f"Run again with --yes: tools/tickets.py abandon {tid} --yes")
        return 1
    sha = git_out("rev-parse", "--short", f"refs/heads/{branch}") if has_branch(branch) else "unknown"
    if tree:
        git_out("worktree", "remove", "--force", str(tree), timeout=SLOW)
    doc = Doc(t.path, text)
    old = doc.meta.get("state")
    new = "ready" if old in ("in_progress", "review") else old
    doc.set("state", new)
    doc.set("updated", today())
    doc.append_to_section("Log", f"- {today()} {args.who or default_who()}: {old} -> {new}. Abandoned {branch} (was at {sha}), "
                          f"working tree and branch removed{carried_block_reason(doc) if new == 'blocked' else ''}")
    doc.save()
    if has_branch(branch):
        git_out("branch", "-D", branch)
    print(f"{tid}: abandoned, now {new}. {rel} is not committed yet: look at it and commit it")
    problems = [msg for name, msg in run_check()[0] if name == t.path.name]
    for msg in problems:
        print(f"!! {rel}: {msg}")
    return 0


def cmd_claude_setup(args):
    """Copies tools/claude/ into .claude/ without replacing anything that is already there."""
    src, dst = ROOT / "tools" / "claude", ROOT / ".claude"
    copied = kept = 0
    files = sorted(p for p in src.rglob("*") if p.is_file())
    if args.check:
        missing = differs = 0
        for f in files:
            target = dst / f.relative_to(src)
            name = target.relative_to(ROOT)
            if not target.is_file():
                missing += 1
                print(f"missing {name}: claude-setup installs it")
            elif target.read_bytes() != f.read_bytes():
                differs += 1
                print(f"differs {name}: may be your own change; for the template's version delete it and run claude-setup")
            else:
                print(f"present {name}")
        print(f"{len(files) - missing - differs} present, {missing} missing, {differs} different. Nothing was changed.")
        return 1 if missing or differs else 0
    for f in files:
        target = dst / f.relative_to(src)
        if target.exists():
            kept += 1
            if target.read_bytes() != f.read_bytes():
                print(f"kept your own {target.relative_to(ROOT)} (differs from tools/claude/{f.relative_to(src)})")
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(f, target)
        copied += 1
        print(f"installed {target.relative_to(ROOT)}")
    print(f"{copied} file(s) installed, {kept} already there. Restart Claude Code to load them.")
    return 0


def main():
    ap = argparse.ArgumentParser(description="Build tickets and work sessions of this repository.")
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("check", help="verify every ticket and session").set_defaults(fn=cmd_check)
    sub.add_parser("status", help="what a session starts with").set_defaults(fn=cmd_status)
    p = sub.add_parser("list", help="tickets that are not finished")
    p.add_argument("--state", choices=STATES)
    p.add_argument("--all", action="store_true", help="also done and dropped tickets")
    p.add_argument("--tests", action="store_true", help="tickets that wait for a functional test, with what to try")
    p.set_defaults(fn=cmd_list)
    sub.add_parser("next", help="tickets that can be started now, with their agent").set_defaults(fn=cmd_next)
    p = sub.add_parser("show")
    p.add_argument("id")
    p.set_defaults(fn=cmd_show)
    p = sub.add_parser("new", help="create a draft ticket")
    p.add_argument("title")
    p.add_argument("--type", choices=TYPES, default="feature")
    p.add_argument("--tier", choices=tuple(TIERS), default=None, help="default: standard (small with --quick)")
    p.add_argument("--quick", action="store_true", help="a one-line fix: compact template, tier small")
    p.add_argument("--depends", nargs="*", default=[])
    p.set_defaults(fn=cmd_new)
    p = sub.add_parser("state", help="move a ticket to another state")
    p.add_argument("id")
    p.add_argument("state", choices=STATES)
    p.add_argument("-m", "--message")
    p.add_argument("--who")
    p.set_defaults(fn=cmd_state)
    p = sub.add_parser("log", help="add an entry to a ticket's log")
    p.add_argument("id")
    p.add_argument("text")
    p.add_argument("--who")
    p.set_defaults(fn=cmd_log)
    p = sub.add_parser("testplan", help="every open functional test as one Markdown document")
    form = p.add_mutually_exclusive_group()
    form.add_argument("--title", help="heading of the document")
    form.add_argument("--github", action="store_true", help="as the body of the GitHub issue, with a mark per item")
    form.add_argument("--from-issue", action="store_true", help="tick in the tickets what is ticked in that issue")
    p.add_argument("--keep", metavar="FILE", help="with --github: a former body, whose ticks stay")
    p.add_argument("--dry-run", action="store_true", help="with --from-issue: only print")
    p.add_argument("--who", help="with --from-issue: the name in the log")
    p.set_defaults(fn=cmd_testplan)
    p = sub.add_parser("test", help="set whether a ticket still waits for its functional test, or tick its items")
    p.add_argument("id")
    p.add_argument("value", choices=TEST_VALUES[1:] + ("tick",))
    p.add_argument("numbers", nargs="*", type=int, help="with tick: the numbers of the items")
    p.add_argument("-m", "--message")
    p.add_argument("--who")
    p.set_defaults(fn=cmd_test)
    p = sub.add_parser("start", help="give a ready ticket its own branch and working tree")
    p.add_argument("id")
    p.add_argument("--who")
    p.set_defaults(fn=cmd_start)
    p = sub.add_parser("finish", help="stage the squash merge of a reviewed ticket branch")
    p.add_argument("id")
    p.add_argument("--cleanup", action="store_true", help="remove working tree and branch of a done, committed ticket")
    p.add_argument("--who")
    p.set_defaults(fn=cmd_finish)
    p = sub.add_parser("abandon", help="remove working tree and branch of dropped work, keep the ticket")
    p.add_argument("id")
    p.add_argument("--yes", action="store_true", help="really remove, including uncommitted work")
    p.add_argument("--who")
    p.set_defaults(fn=cmd_abandon)
    p = sub.add_parser("claude-setup", help="install agents, skills and the status hook into .claude/")
    p.add_argument("--check", action="store_true", help="change nothing: say what is present, missing or different")
    p.set_defaults(fn=cmd_claude_setup)
    p = sub.add_parser("session", help="start or end a work session")
    p.add_argument("action", choices=("start", "end", "show"))
    p.set_defaults(fn=cmd_session)
    args = ap.parse_args()
    sys.exit(args.fn(args))


if __name__ == "__main__":
    main()
