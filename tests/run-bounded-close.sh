#!/usr/bin/env bash
# Run with: bash tests/run-bounded-close.sh
set -eu
cd -- "$(dirname -- "$0")"
work=$(mktemp -d "$PWD/.bounded-close.XXXXXX")
trap 'rm -rf -- "$work"' EXIT

printf 'Build (C++11, 30s + 1s kill grace)\n'
TMPDIR="$work" timeout -k 1s 30s "${CXX:-c++}" -std=c++11 -pthread \
    bounded_close.cpp -o "$work/bounded_close"

result=0
for scenario in transfer partial-close full-close threaded-release; do
    printf '\n%s (2s + 1s kill grace)\n' "$scenario"
    rc=0
    timeout -k 1s 2s "$work/bounded_close" "$scenario" || rc=$?
    case "$rc" in
        0) printf 'PASS: %s\n' "$scenario" ;;
        124|137) printf 'FAIL: %s exceeded deadline (exit %s)\n' "$scenario" "$rc"; result=1 ;;
        *) printf 'FAIL: %s (exit %s)\n' "$scenario" "$rc"; result=1 ;;
    esac
done
exit "$result"
