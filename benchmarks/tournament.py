#!/usr/bin/env python3

import argparse
import os
from pathlib import Path
import subprocess

def version_key(name: str):
    try:
        version = name.split("_")[0][1:]
        return [int(num) for num in version.split(".")]
    except:
        return []

def main():
    parser = argparse.ArgumentParser(description="Tool for running chess engine matches")
    parser.add_argument("engine1", nargs="?", help="Name of the first engine, optional with --all")
    parser.add_argument("-g", "--games", type=int, default=20, help="Number of rounds per pair, each round is 2 games")
    parser.add_argument("-t", "--time", type=str, default="5+0.1", help="Time control")
    parser.add_argument("-o", "--opponents", type=int, help="Play against number of latest versions (default: 3, with --all: every engine)")
    parser.add_argument("-d", "--dir", type=str, default=".", help="Directory for script to use")
    parser.add_argument("-a", "--all", action="store_true", help="All engines play against each other")
    args = parser.parse_args()

    if args.engine1 is None and not args.all:
        parser.error("engine1 is required unless --all is used")
    if args.opponents is not None and args.opponents < 1:
        parser.error("--opponents must be at least 1")

    engine1 = args.engine1
    games = args.games
    time = args.time
    dir = args.dir

    script_dir = Path(__file__).parent.absolute()
    results_dir = script_dir / dir / "results"
    results_dir.mkdir(parents=True, exist_ok=True)
    engines_dir = script_dir / dir / "engines"

    engines = [p.name for p in engines_dir.glob("*")]
    engines.sort(key=version_key)

    if engine1 is not None and engine1 not in engines:
        print(f"Engine {engine1} isn't present in {engines_dir}")
        return

    opponents = [eng for eng in engines if eng != engine1]
    if args.opponents is not None:
        opponents = opponents[-args.opponents:]
    elif not args.all:
        opponents = opponents[-3:]

    # in gauntlet the first engine plays against all the others
    players = opponents if engine1 is None else [engine1] + opponents
    if len(players) < 2:
        print(f"At least 2 engines are needed in {engines_dir}")
        return

    if args.all:
        mode = "roundrobin"
        pairs = len(players) * (len(players) - 1) // 2
        results_file = results_dir / "all_roundrobin.pgn"
    else:
        mode = "gauntlet"
        pairs = len(opponents)
        results_file = results_dir / f"{engine1}_gauntlet.pgn"

    print("Players:\n" + "\n".join(players))
    # -repeat plays every opening twice, with colors reversed
    print(f"Mode: {mode}, total games: {pairs * games * 2}")

    command = ["./tools/fastchess"]
    for eng in players:
        command += ["-engine", f"cmd=./{dir}/engines/{eng}", f"name={eng}"]

    command += [
        "-tournament", mode,
        "-rounds", str(games), "-repeat",
        "-each", f"tc={time}",
        "-openings", "file=UHO_2024_8mvs_+090_+099.pgn", "format=pgn", "order=random",
        "-concurrency", str(8),
        "-recover",
        "-pgnout", f"file={results_file}",
    ]

    subprocess.run(command)
    
    files = [str(p) for p in results_dir.glob("*_gauntlet.pgn")]
    files += [str(p) for p in results_dir.glob("*_roundrobin.pgn")]
    leaderboard = results_dir / "leaderboard.txt"

    baseline = "v1_base" if engines.count("v1_fixed") else players[0]

    subprocess.run([
        "./tools/ordo",
        "-a", "0", "-A", baseline, "-Q",
        "-o", str(leaderboard),
        "--aliases=aliases.txt",
        f"--groups={dir}/results/groups.txt",
        "-j", f"{dir}/results/h2h.txt",
        "--"
    ] + files)
    
    print("\n".join(leaderboard.read_text().splitlines()[:20]))

if __name__ == "__main__":
    main()