#!/usr/bin/env python3
import argparse
from pathlib import Path
import shutil
import subprocess
import sys

SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent
ENGINES_DIR = SCRIPT_DIR / "engines"


def run(*cmd):
    subprocess.run([str(part) for part in cmd], cwd=PROJECT_ROOT, check=True)


def save_engine(build_dir, name):
    ENGINES_DIR.mkdir(parents=True, exist_ok=True)
    shutil.copy2(build_dir / "src" / "cli" / "cli", ENGINES_DIR / name)


def build_current():
    run("cmake", "--workflow", "--preset", "release")
    save_engine(PROJECT_ROOT / "build" / "release", "dev")


def build_tag(tag):
    source_dir = PROJECT_ROOT / "build" / "tags" / "src"
    build_dir = PROJECT_ROOT / "build" / "tags" / "build"

    run("git", "worktree", "add", "--detach", source_dir, f"refs/tags/{tag}")
    try:
        run("cmake", "-G", "Ninja", "-S", source_dir, "-B", build_dir,
            "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_CXX_COMPILER=clang++")
        run("cmake", "--build", build_dir, "--target", "cli")
        save_engine(build_dir, tag)
    finally:
        run("git", "worktree", "remove", "--force", source_dir)


def main():
    parser = argparse.ArgumentParser(
        description="Build tool for chess engine supporting git history"
    )
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("git_tag", nargs="?", help="The git tag of the engine version")
    group.add_argument("--current", action="store_true", help="Build the current version")
    args = parser.parse_args()

    try:
        if args.current:
            build_current()
        else:
            build_tag(args.git_tag)
        print("Finished.")
    except subprocess.CalledProcessError as error:
        sys.exit(f"ERROR: command failed: {' '.join(error.cmd)}")

if __name__ == "__main__":
    main()