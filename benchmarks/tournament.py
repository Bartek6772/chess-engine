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
    parser.add_argument("engine1", help="Name of the first engine")
    parser.add_argument("-g", "--games", type=int, default=20, help="Number of games")
    parser.add_argument("-t", "--time", type=str, default="5+0.1", help="Time control")
    parser.add_argument("-o", "--opponents", type=int, default=3, help="Play against number of latest versions")
    parser.add_argument("-d", "--dir", type=str, default=".", help="Directory for script to use")
    parser.add_argument("-a", "--all", action="store_true", help="Play against each other")
    args = parser.parse_args()

    engine1 = args.engine1
    games = args.games
    time = args.time
    dir = args.dir

    script_dir = Path(__file__).parent.absolute()
    results_dir = script_dir / dir / "results"
    results_dir.mkdir(parents=True, exist_ok=True)
    results_file = results_dir / f"{engine1}_gauntlet.pgn"
    engines_dir = script_dir / dir / "engines"

    command = [
        "./tools/fastchess",
        "-engine", f"cmd=./{dir}/engines/{engine1}", f"name={engine1}",
    ]

    engines = [p.name for p in engines_dir.glob("*")]

    if engines.count(engine1) == 0:
        print(f"Engine {engine1} isn't present in {engines_dir}")
        return

    # engines.remove(engine1)
    engines.sort(key=version_key)
    opponents = [eng for eng in engines if eng != engine1][(-args.opponents):]

    # engine_idx = engines.index(engine1)
    # opponents = engines[max(0, engine_idx - args.opponents):engine_idx]
    print("Opponents:\n" + "\n".join(opponents))

    for eng in opponents:
        command.append("-engine")
        command.append(f"cmd=./{dir}/engines/{eng}")
        command.append(f"name={eng}")

    mode = "gauntlet" if not args.all else "roundrobin"

    command += [
        "-tournament", mode,
        "-rounds", str(games), "-repeat",
        "-each", f"tc={time}",
        "-openings", "file=UHO_2024_8mvs_+090_+099.pgn", "format=pgn", "order=random",
        "-concurrency", str(8),
        "-recover",
        "-pgnout", f"file={results_file}",
    ]

    # print(engines)
    # print(opponents)
    # return

    subprocess.run(command)
    
    files = [str(p) for p in results_dir.glob("*_gauntlet.pgn")]
    leaderboard = results_dir / "leaderboard.txt"

    baseline = "v1_base" if engines.count("v1_fixed") else engine1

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