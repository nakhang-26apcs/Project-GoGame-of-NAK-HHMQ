#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"

clang++ -std=c++17 -Wall -Wextra -I include src/main.cpp src/Board.cpp src/Game.cpp -o main
./main