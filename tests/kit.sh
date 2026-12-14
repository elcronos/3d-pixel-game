#!/usr/bin/env bash
# Run all renderer-independent C++ regressions, keeping concurrent runs isolated.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $(uname -s) == Darwin && -d /Library/Developer/CommandLineTools ]]; then
    export DEVELOPER_DIR="${DEVELOPER_DIR:-/Library/Developer/CommandLineTools}"
fi
mkdir -p build
out="$(mktemp -d "$PWD/build/kit.XXXXXXXX")"
trap 'rm -r -- "$out"' EXIT
for test in controls motion strategy adventure orchard; do
    echo "Testing $test"
    "${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Ilib "tests/$test.cpp" -o "$out/$test"
    "$out/$test"
done
