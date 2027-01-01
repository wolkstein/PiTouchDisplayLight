---
id: T-0092
title: "Automatic checks for memory faults on GitHub: sanitizers, an analyzer, a fuzzer"
type: feature
state: draft
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: []
context: []
commits: []
---

## Goal

The read of the whole code (T-0082) found faults by reading. Some kinds of fault in C can be found
by a machine with every push. Today the build uses `-Wall -Wextra` and the touch test can run its
marked cases under valgrind by hand. The idea: more of this, run by the check on GitHub.

## Context

Thought of by the maintainer on 2027-01-01. Candidates, from cheap to costly:

- A second build of the app with `-fsanitize=address,undefined` (needs glibc or clang, not the
  musl image), and the render and touch checks run with it. Finds writes outside a buffer, use
  after free (the kind T-0088 names), undefined casts and shifts, at the moment they happen.
- `-Wconversion` or clang's `-fsanitize=implicit-conversion` for values cut from 64 to 32 bits.
  Likely noisy with LVGL's headers; to be tried on the app's own files only.
- A static analyzer: `gcc -fanalyzer`, `clang --analyze` or cppcheck; CodeQL is free for a public
  repository and runs as a GitHub workflow of its own.
- A fuzzer (libFuzzer) for the parts that read input from outside: the WebSocket frames (`ws.c`),
  the layout (`config.c`), the answers of the map server (`places.c`), the HTTP request (`web.c`).
- What a machine does not find: the wrap of the clock (T-0085) is defined arithmetic, and the
  logic faults of T-0086, T-0088 and T-0089. Those need tests that go there; T-0085 adds a way to
  start the clock before the wrap, which could become a standing case.
- Limits: the runner has no display; everything runs through `--snapshot` and the scripted finger,
  as today. The time of the check on GitHub should stay in minutes.

## Scope

Decided by the maintainer on 2027-01-01: all three are set up on GitHub, the sanitizer build, a
static analyzer and a fuzzer. The repository is public, so the standard runners cost nothing for
any of them. To be written with the plan: which analyzer, which inputs the fuzzer gets and for
how long per run, and whether this is one ticket or three.

## Acceptance criteria

- [ ] _To be written with the plan_

## Verification

_To be written with the plan._

## Functional test

_None._

## Log

- 2027-01-01 planner-fable: draft written from the maintainer's idea.
- 2027-01-01 planner-fable: the maintainer decided that all three kinds are set up.

## Result
