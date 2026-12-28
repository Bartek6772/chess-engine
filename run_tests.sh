#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"

if [ -n "$1" ]; then
    cmake --build --preset debug
    ctest --preset debug -R "$1"
else
    cmake --workflow --preset debug
fi