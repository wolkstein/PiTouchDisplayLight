"""The functional tests as the body of a GitHub issue, and the ticks read back from it.

Part of tools/tickets.py ("testplan --github" and "testplan --from-issue"), which imports it; what
needs the tickets is called on the module that is passed in as 'tool'.  The issue is written by
.github/workflows/tests.yaml.  See "Functional test" in docs/development/workflow.md.

Whatever is read from the issue is data from outside: of its body only lines of the exact form of a
ticked mark are used.  Of such a line the ticket number and the item number say which item is meant,
and the text after them is only compared: a number is a position, so the tick counts only when that
text is still the text of the item.  What is ticked in its ticket is written struck through, which is
not that form: such a line is never read back.
"""
import argparse
import http.client
import json
import os
import re
import sys
import urllib.error
import urllib.request

API = "https://api.github.com"
# The workflow uses the same label and finds only issues written by the same author.
LABEL = "functional-tests"
AUTHOR = "github-actions[bot]"
# A ticked item as body() writes it, for example "- [x] **T-0057.3** text".
TICKED = re.compile(r"- \[[xX]\] \*\*(T-[0-9]{4})\.([1-9][0-9]{0,2})\*\*(?= |$)(.*)")
# The most characters the body gets; GitHub refuses one of more than 65536.
LIMIT = 60000
CHANGED = "not taken, the item has changed since the list was written"
# The remote URL of a repository on github.com, in its https, ssh and short forms.
REMOTE = re.compile(r"(?:(?:https|ssh)://(?:[^/@]*@)?github\.com(?::[0-9]+)?/|(?:[^/@]*@)?github\.com:)"
                    r"([\w.-]+/[\w.-]+?)(?:\.git)?/?")
INTRO = """These are the functional tests of this project: each is tried for real, on \
the thing that was made. The list is generated from the tickets of the repository, so a change to its text is lost. \
Tick what was tried and worked; there is nothing else to do. The ticks are read back into the tickets, and the list \
is written anew after a push to `main`. A line that is struck through has been tried and is recorded in the tickets."""


def ticked_marks(text):
    """The ticked marks of an issue body in their order: {(ticket id, item number): the texts of its lines}.

    Of a text only the whitespace at its two ends is dropped (the space after the mark, a carriage
    return, trailing spaces): anything else that differs makes it another text.
    """
    found = {}
    for line in text.splitlines():
        m = TICKED.match(line)
        if m:
            found.setdefault((m.group(1), int(m.group(2))), set()).add(m.group(3).strip())
    return found


def listed(tool):
    """The tickets of the list, newest first: those that wait for their test and those that are confirmed,
    each as [(id, title, [(number, done, text)])].  Every item of a confirmed ticket is done."""
    pending, confirmed = [], []
    for t in sorted(tool.load_view(), key=lambda d: d.meta.get("id", ""), reverse=True):
        value = t.meta.get("functional_test")
        if value not in ("pending", "confirmed"):
            continue
        items = tool.test_items(t.sections().get("Functional test", ""))
        items = [(n, done or value == "confirmed", text) for n, (done, text) in enumerate(items, 1)]
        (pending if value == "pending" else confirmed).append((t.meta.get("id", "?"), t.meta.get("title", ""), items))
    return pending, confirmed


def item_line(tid, n, done, text, kept):
    """An item of the body.  A done one is struck through, which TICKED does not match."""
    mark = f"**{tid}.{n}**"
    if done:
        return f"- [x] ~~{f'{mark} {text}'.rstrip()}~~"
    return f"- [{'x' if (tid, n) in kept else ' '}] {mark} {text}"


def body(tool, former):
    """The body of the issue.

    former is the body that is replaced: what is ticked there, still open and still has the same
    text stays ticked.  A tick on an item with another text is named on stderr.  A body longer than
    LIMIT leaves out the oldest confirmed tickets.
    """
    pending, confirmed = listed(tool)
    current = {(tid, n): text for tid, _, items in pending for n, _, text in items}
    ticked = ticked_marks(former)
    kept = {mark for mark, texts in ticked.items() if mark in current and current[mark] in texts}
    for tid, n in ticked:
        if (tid, n) in current and (tid, n) not in kept:
            print(f"{CHANGED}: {tid}.{n}", file=sys.stderr)

    top = [INTRO]
    for tid, title, items in pending:
        top.append(f"\n## {tid}: {title}\n")
        top += [item_line(tid, n, done, text, kept) for n, done, text in items]
    todo = [sum(not done for _, done, _ in items) for _, _, items in pending]
    done = sum(done for _, _, items in pending + confirmed for _, done, _ in items)
    if any(todo):
        last = f"{sum(n > 0 for n in todo)} ticket(s) with {sum(todo)} open item(s), {done} item(s) done."
    else:
        last = f"**No functional test is open.** {done} item(s) done."
    all_ticked = [tid for (tid, _, _), n in zip(pending, todo) if not n]
    if all_ticked:
        last += f" All items ticked, still to be confirmed: {', '.join(all_ticked)}."

    for left_out in range(len(confirmed) + 1):
        folded = []
        if confirmed:
            noun = "ticket" if len(confirmed) == 1 else "tickets"
            folded.append(f"\n<details><summary>Confirmed: {len(confirmed)} {noun}</summary>")
            for tid, title, items in confirmed[:len(confirmed) - left_out]:
                folded.append(f"\n### {tid}: {title}\n")
                folded += [item_line(tid, n, True, text, kept) for n, _, text in items]
            if left_out:
                folded.append(f"\n{left_out} older confirmed ticket(s) are left out here, the list would be too long.")
            folded.append("\n</details>")
        text = "\n".join(top + folded + ["\n" + last])
        if len(text) < LIMIT:  # print() adds the last line end
            break
    return text


def repository(tool):
    """owner/name of the repository on GitHub, from the URL of the remote origin."""
    r = tool.git("remote", "get-url", "origin")
    url = r.stdout.strip() if r and r.returncode == 0 else ""
    if not url:
        raise SystemExit("There is no remote 'origin' to find the repository on GitHub by. Nothing was changed.")
    m = REMOTE.fullmatch(url)
    if not m:
        raise SystemExit("The URL of the remote 'origin' is not one of a repository on github.com "
                         "(git remote get-url origin). Nothing was changed.")
    return m.group(1)


def fetch_body(repo):
    """The body of the one open issue of the list; stops with a message when there is no such one."""
    request = urllib.request.Request(f"{API}/repos/{repo}/issues?state=open&labels={LABEL}&per_page=100",
                                     headers={"Accept": "application/vnd.github+json", "User-Agent": "tickets.py"})
    token = os.environ.get("GITHUB_TOKEN", "").strip()
    if token:  # unredirected: the token does not follow a redirect to somewhere else
        request.add_unredirected_header("Authorization", f"Bearer {token}")
    try:
        with urllib.request.urlopen(request, timeout=30) as answer:
            issues = json.load(answer)
        # The list of issues holds pull requests too.
        issues = [i for i in issues if "pull_request" not in i]
        own = [i for i in issues if i["user"]["login"] == AUTHOR]
        others = ", ".join(f"#{int(i['number'])} by {i['user']['login']}" for i in issues)
        numbers = ", ".join(f"#{int(i['number'])}" for i in own)
        text = (own[0]["body"] or "") if len(own) == 1 else ""
        if not isinstance(text, str):
            raise TypeError
    except urllib.error.HTTPError as e:
        hint = ("Set GITHUB_TOKEN to a token that may read the issues (a private repository needs one, and without "
                "one GitHub allows only a few requests an hour).") if e.code in (401, 403, 404, 429) else "Try again later."
        raise SystemExit(f"GitHub answered {e.code} {e.reason} for the issues of {repo}. {hint} Nothing was changed.")
    except (OSError, http.client.HTTPException) as e:
        raise SystemExit(f"GitHub cannot be reached: {getattr(e, 'reason', e)}. Check the network. Nothing was changed.")
    except (ValueError, TypeError, KeyError):  # without the text of the error, which could show the token
        raise SystemExit("The answer of GitHub cannot be read (if GITHUB_TOKEN is set, check it). Nothing was changed.")
    if not issues:
        raise SystemExit(f"{repo} has no open issue with the label {LABEL}. The workflow tests.yaml creates it after a "
                         "push to main; it can also be run by hand on GitHub. Nothing was changed.")
    if not own:
        raise SystemExit(f"No open issue with the label {LABEL} in {repo} is written by {AUTHOR} ({others}); "
                         "nothing is read from another one. Nothing was changed.")
    if len(own) > 1:
        raise SystemExit(f"{repo} has more than one open issue with the label {LABEL} by {AUTHOR}: {numbers}. "
                         "Close all but one. Nothing was changed.")
    return text


def from_issue(tool, args):
    """Ticks in the tickets what is ticked in the issue; returns the exit code.  Commits nothing."""
    ticked = ticked_marks(fetch_body(repository(tool)))
    if not ticked:
        print("Nothing is ticked in the issue.")
        return 0
    wanted = {}
    for tid, n in ticked:
        wanted.setdefault(tid, []).append(n)
    by_id = {t.meta.get("id"): t for t in tool.load_tickets()}
    main, trees = tool.worktrees()
    failed = count = 0
    for tid, numbers in wanted.items():
        marks = ", ".join(f"{tid}.{n}" for n in numbers)
        t = by_id.get(tid)
        if t is None:
            print(f"unknown mark(s), there is no such ticket: {marks}")
            continue
        tree = tool.holding_tree(tid, main, trees)
        if tree and tree != tool.ROOT.resolve():
            print(f"{tid} is skipped, it is held by its working tree {tree}: {marks}")
            continue
        items = tool.test_items(t.sections().get("Functional test", ""))
        todo = []
        for n in numbers:
            if n > len(items):
                print(f"unknown mark, {tid} has no item {n}: {tid}.{n}")
            elif items[n - 1][1] not in ticked[tid, n]:
                print(f"{CHANGED}: {tid}.{n}")
            elif items[n - 1][0]:
                print(f"ticked already: {tid}.{n}")
            else:
                todo.append(n)
        if not todo:
            continue
        which = ", ".join(str(n) for n in sorted(todo))
        if t.meta.get("functional_test") != "pending":
            print(f"{tid} does not wait for a functional test, item(s) {which} are not ticked")
        elif args.dry_run:
            count += len(todo)
            print(f"{tid}: would tick item(s) {which}")
            if all(done or n in todo for n, (done, _) in enumerate(items, 1)):
                print(f"All items would be ticked. Then: tools/tickets.py test {tid} confirmed")
        elif tool.cmd_tick(argparse.Namespace(numbers=todo, message="ticked on GitHub", who=args.who), t):
            failed = 1
        else:
            count += len(todo)
    if args.dry_run:
        print(f"Dry run: {count} item(s) would be ticked, nothing was changed.")
    else:
        print(f"{count} item(s) ticked." + (" Nothing is committed: look at tickets/ and commit it." if count else ""))
    return failed
