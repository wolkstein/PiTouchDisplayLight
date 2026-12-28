# Tickets

One Markdown file per task, managed with `tools/tickets.py`. Sessions are in `sessions/`.
The rules are in [docs/development/workflow.md](../docs/development/workflow.md).

```
python3 tools/tickets.py status
python3 tools/tickets.py list --all
python3 tools/tickets.py new "Title" --type feature --tier standard
python3 tools/tickets.py state T-0017 in_progress
python3 tools/tickets.py check
```

Tickets T-0001 to T-0014 were written afterwards, on 28 December 2026, from the commit history
and the notes of the first two days of development. They record what was built, why, and what
was and was not verified on real hardware.
