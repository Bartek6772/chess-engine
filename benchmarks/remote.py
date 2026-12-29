#!/usr/bin/env python3
"""Run one match on the server. Takes the same options as run.py."""

import argparse
from datetime import datetime
from pathlib import Path
import shlex
import subprocess
import sys

HOST = "agh"
REMOTE_ROOT = "~/Projects/chess-engine"
FASTCHESS = f"{REMOTE_ROOT}/fastchess"
OPENINGS = "UHO_2024_8mvs_+090_+099.pgn"
CONCURRENCY = "2"  # the server has 2 cores
BENCH_DIR = Path(__file__).resolve().parent


def run(*cmd):
    subprocess.run(cmd, cwd=BENCH_DIR, check=True)


def upload(job_dir, engines):
    run("ssh", HOST, f"mkdir -p {job_dir}/engines && ln -s {REMOTE_ROOT}/{OPENINGS} {job_dir}/")
    run("scp", "run.py", f"{HOST}:{job_dir}/")
    run("scp", *[f"engines/{name}" for name in engines], f"{HOST}:{job_dir}/engines/")


def play(job_dir, match):
    command = f"cd {job_dir} && python3 run.py --fastchess {FASTCHESS} {shlex.join(match)}"
    # -t gives fastchess a terminal, so the output is live and Ctrl+C reaches it
    subprocess.run(["ssh", "-t", HOST, command])


def download(job_dir):
    target = BENCH_DIR / "results" / "remote" / Path(job_dir).name
    target.mkdir(parents=True)
    run("scp", f"{HOST}:{job_dir}/results/*.pgn", f"{target}/")
    print(f"Saved in {target}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("engine1", help="Name of the first engine")
    parser.add_argument("engine2", help="Name of the second engine")
    parser.add_argument("-s", "--save", action="store_true", help="Download the games afterwards")
    args, options = parser.parse_known_args()

    engines = [args.engine1, args.engine2]
    for name in engines:
        if not (BENCH_DIR / "engines" / name).exists():
            sys.exit(f"Engine {name} doesn't exist, build it first")

    # A -c given by the user comes later, so it replaces the default
    match = [*engines, "-c", CONCURRENCY, *options]
    if args.save:
        match.append("-s")

    job_dir = f"{REMOTE_ROOT}/{datetime.now():%Y%m%d-%H%M%S}"
    try:
        upload(job_dir, engines)
        play(job_dir, match)
        if args.save:
            download(job_dir)
    except subprocess.CalledProcessError as error:
        sys.exit(f"ERROR: {error.cmd[0]} failed")


if __name__ == "__main__":
    main()
