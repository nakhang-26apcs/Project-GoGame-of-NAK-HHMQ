#!/usr/bin/env bash
set -e

cd "$(dirname "$0")"
build_dir="build/macos-ui"

cmake -S . -B "$build_dir" -G "Unix Makefiles"
cmake --build "$build_dir" --target GoGui --parallel

exec "$build_dir/GoGui.app/Contents/MacOS/GoGui"

