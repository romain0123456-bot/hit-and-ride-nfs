#!/usr/bin/env bash
# Run after building the game and fetching the normal assets.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $(uname -s) == Darwin ]]; then bin=./rash; else bin=./build/linux/hit-and-ride; fi
if [[ ! -x "$bin" || ! -f assets/.complete ]]; then
    echo "Build the game and launch it once to fetch assets first." >&2
    exit 1
fi
out=$(mktemp -d "${TMPDIR:-/tmp}/ride-graphics.XXXXXX")
echo "Images and logs: $out"
run_scene() {
    local name=$1
    shift
    "$bin" --bench --track city --seed 3 --riders 5 --cars 12 --s 220 --speed 38 \
        --secs 6 --size 1920x1080 --ss 0.67 --shot "$out/$name.png" "$@" \
        | tee "$out/$name.log"
    test -s "$out/$name.png"
    grep '^BENCH ' "$out/$name.log" >> "$out/timings.txt"
}
run_scene midday --hour 13 --rain 0 --cam 0
run_scene sunset --hour 19.1 --rain 0 --cam 0
run_scene wet --hour 23.25 --rain .88 --cam 0
run_scene visor --hour 23.25 --rain .88 --cam 3
echo "GPU timings for $out"
cat "$out/timings.txt"
