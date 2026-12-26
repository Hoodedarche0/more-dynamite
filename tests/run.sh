#!/bin/sh
# Checks the built mod against your own copy of the game. 64-bit Linux or WSL, after python3 build.py.
# Usage: tests/run.sh /path/to/dirttown.exe
set -e
cd "$(dirname "$0")/.."
[ -n "$1" ] || { echo "Usage: tests/run.sh /path/to/dirttown.exe"; exit 2; }
clang++ -std=c++17 -Wall "-D__declspec(x)=" -O1 -mno-red-zone tests/test_against_game.cpp -o build/test_game
build/test_game "$1" dist/more-dynamite.dll
