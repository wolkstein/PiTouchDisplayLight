#!/usr/bin/env python3
"""Feeds the parsers that read input from outside with random and mutated input, under the sanitizers.

    python3 tools/fuzz.py [--out DIR] [SECONDS] [TARGET ...]
    python3 tools/fuzz.py --replay FILE TARGET

Runs the targets of tools/check/fuzz (libFuzzer) in the image that `tools/check.py fuzz` builds, which is the
command to use; this script builds nothing. Each target runs for SECONDS (60), several at a time. Without a TARGET
those named in tools/check/fuzz/left_out.json are left out: they have a known finding. A crash, a hang or a report of a
sanitizer fails the target, and the input that caused it is kept in DIR (without --out in a new folder for
temporary files). --replay gives one such input to a target again and shows the log of the app. Exit code 0 only when
nothing was found. Described in docs/development/building.md.

Needs Docker on Linux. Standard library only.
"""
import argparse
import concurrent.futures
import glob
import json
import os
import re
import subprocess
import sys
import tempfile
import time

CHECK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "check")
FUZZ = os.path.join(CHECK, "fuzz")
IMAGE = "pi-touch-display-light:fuzz"               # also named in check.py
LEFT_OUT = os.path.join(FUZZ, "left_out.json")      # {target: why, with the ticket}
SECONDS = 60
HANG = 10                                           # one input that takes longer (s) is a finding
MAX_LEN = 16384                                     # bytes of one input
MORE_SEEDS = {"config": os.path.join(CHECK, "layouts")}     # beside corpus/TARGET


def targets():
    return sorted(os.path.splitext(os.path.basename(path))[0] for path in glob.glob(os.path.join(FUZZ, "*.c"))
                  if os.path.basename(path) != "common.c")


def docker(name, mounts, command, timeout):
    """Runs a command in the image without a network; returns its exit code (None: given up) and its output."""
    container = f"ptdl-fuzz-{os.getpid()}-{name}"
    args = ["docker", "run", "--rm", "--init", "--name", container, "--network", "none",
            "--user", f"{os.getuid()}:{os.getgid()}"]
    for mount in mounts:
        args += ["-v", mount]
    try:
        done = subprocess.run(args + command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                              errors="replace", timeout=timeout)
        return done.returncode, done.stdout
    except subprocess.TimeoutExpired as e:
        subprocess.run(["docker", "rm", "-f", container], capture_output=True)
        output = e.stdout or b""
        return None, output.decode(errors="replace") if isinstance(output, bytes) else output


def fuzz(target, seconds, out):
    """Runs one target; returns whether it passed and the lines to print."""
    seeds = [os.path.join(FUZZ, "corpus", target)] + ([MORE_SEEDS[target]] if target in MORE_SEEDS else [])
    mounts = [f"{folder}:/seeds{i}:ro" for i, folder in enumerate(seeds)] + [f"{out}:/out"]
    code, log = docker(target, mounts, [
        IMAGE, "sh", "-c", 'mkdir /tmp/new && exec "$@"', "sh", f"/fuzz/{target}", f"-max_total_time={seconds}",
        f"-timeout={HANG}", f"-max_len={MAX_LEN}", f"-dict=/fuzz/{target}.dict", f"-artifact_prefix=/out/{target}-",
        "-print_final_stats=1", "/tmp/new"] + [f"/seeds{i}" for i in range(len(seeds))], seconds + 120)
    runs = re.search(r"^stat::number_of_executed_units: (\d+)", log, re.M)
    if code == 0 and runs:
        return True, [f"{int(runs.group(1))} inputs in {seconds} s"]
    # Of the log only the report: the lines before it say how the search went; nor libFuzzer's own part of the stack
    found = re.search(r"^(==\d+==|\S+: runtime error:|fuzz target: )", log, re.M)
    lines = [line for line in log[found.start() if found else 0:].splitlines()
             if line.strip() and not re.match(r"stat::|0x|artifact_prefix|MS: |.*\(/fuzz/", line)]
    kept = re.search(r"Test unit written to /out/(\S+)", log)
    if kept:
        path = os.path.join(out, kept.group(1))
        lines += [f"input kept: {path}", f"again:      python3 tools/fuzz.py --replay {path} {target}"]
    else:
        lines.append("no input was kept" + ("; given up, it did not end by itself" if code is None else f"; exit code {code}"))
    return False, lines if len(lines) < 120 else lines[:60] + ["..."] + lines[-59:]


def replay(path, target):
    # fast_unwind_on_malloc=0: the stacks of a leak reach through cJSON to our code; too slow for the search itself
    code, log = docker(target, [f"{os.path.abspath(path)}:/input:ro"],
                       ["-e", "PTDL_FUZZ_LOG=1", "-e", "ASAN_OPTIONS=fast_unwind_on_malloc=0", IMAGE, f"/fuzz/{target}", f"-timeout={HANG}", "/input"], 120)
    print(log.rstrip())
    print(f"{'PASS  nothing was found' if code == 0 else 'FAIL'}  {target} with {path}")
    return 0 if code == 0 else 1


def main():
    parser = argparse.ArgumentParser(description="Fuzz the parsers that read input from outside")
    parser.add_argument("--out", metavar="DIR", help="where an input that fails is kept")
    parser.add_argument("--replay", metavar="FILE", help="only give this input to the one TARGET")
    parser.add_argument("args", nargs="*", metavar="[SECONDS] [TARGET ...]",
                        help=f"time for each target ({SECONDS}); the targets: {', '.join(targets())}")
    args = parser.parse_args()
    sys.stdout.reconfigure(line_buffering=True)
    names, seconds = args.args, SECONDS
    if names and names[0].isdigit():
        seconds, names = int(names[0]), names[1:]
    unknown = [name for name in names if name not in targets()]
    if unknown:
        parser.error(f"no such target: {', '.join(unknown)} (there are {', '.join(targets())})")
    if seconds < 1:                                 # 0 would mean without an end
        parser.error("SECONDS must be 1 or more")
    if args.replay:
        if len(names) != 1 or not os.path.isfile(args.replay):
            parser.error("--replay needs a file and one TARGET")
        return replay(args.replay, names[0])

    with open(LEFT_OUT, encoding="utf-8") as f:
        left_out = json.load(f)
    stale = [name for name in left_out if name not in targets()]
    if stale:
        parser.error(f"{LEFT_OUT} names no target: {', '.join(stale)}")
    if not names:
        names = [name for name in targets() if name not in left_out]
        for name, why in left_out.items():
            print(f"SKIP  fuzz {name} ({why})")
    if not names:
        print("FAIL  fuzz\n      every target is left out")
        return 1
    if args.out:
        os.makedirs(args.out, exist_ok=True)
    out = os.path.abspath(args.out) if args.out else tempfile.mkdtemp(prefix="ptdl-fuzz-")
    started, passed = time.monotonic(), True
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 1) as pool:
        runs = {name: pool.submit(fuzz, name, seconds, out) for name in names}
        for name, running in runs.items():
            ok, lines = running.result()
            passed = passed and ok
            print(f"PASS  fuzz {name} ({lines[0]})" if ok else "\n      ".join([f"FAIL  fuzz {name}"] + lines))
    if not args.out and not os.listdir(out):
        os.rmdir(out)
    print(f"{len(names)} target(s) in {time.monotonic() - started:.0f} s")
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
