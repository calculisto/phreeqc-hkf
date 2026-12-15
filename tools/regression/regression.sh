#!/usr/bin/env bash
# Regression check: the outputs of PHREEQC's test cases (phreeqc3/examples and
# phreeqc3/mytest) must be identical between
#   - the reference: PHREEQC as imported, without any of our changes (the
#     tree of the latest "Squashed 'phreeqc3/' content" commit made by git
#     subtree), built with its own CMakeLists.txt;
#   - the current tree: this repository, built with the top-level
#     CMakeLists.txt.
#
# Usage: tools/regression/regression.sh [options] COMMAND
#
# Commands:
#   reference [DIR]   build and run the reference in DIR
#                     (default: build/reference)
#   current [DIR]     build and run the current tree in DIR
#                     (default: build/current)
#   compare [A] [B]   compare the outputs of two runs
#                     (default: reference, current)
#   all               reference + current + compare
#
# Options:
#   -j N      number of parallel jobs for building and testing (default: nproc)
#   --long    also run the tests that take more than 600 s (off by default)
#
# Both builds use the same compiler and the same settings (Release).

set -euo pipefail

ROOT=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
JOBS=$(nproc)
LONG=OFF

while [[ $# -gt 0 ]]; do
    case $1 in
        -j) JOBS=$2; shift 2 ;;
        -j*) JOBS=${1#-j}; shift ;;
        --long) LONG=ON; shift ;;
        -h|--help) sed -n '2,26p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) break ;;
    esac
done
COMMAND=${1:-all}; shift || true

CMAKE_OPTIONS=(
    -DCMAKE_BUILD_TYPE=Release
    -DPHRQC_ENABLE_REGRESSION_TESTING=$LONG
)

# Runs the test cases of a configured build, records the results in DIR.
run_tests () {
    local dir=$1 build=$2 outputs=$3
    cmake --build "$build" --parallel "$JOBS" > "$dir/build.log" 2>&1 \
        || { echo "Build failed, see $dir/build.log" >&2; exit 1; }
    # Upstream's CTest only checks that each case runs (with some cases expected
    # to fail); the outputs are compared afterwards.
    (cd "$build" && ctest --parallel "$JOBS" --output-on-failure) \
        > "$dir/ctest.log" 2>&1 || true
    grep -E '^[0-9]+% tests passed' "$dir/ctest.log" || true
    # (grep finds nothing when every test passes)
    { sed -n '/The following tests FAILED/,$p' "$dir/ctest.log" \
        | grep -E '^\s+[0-9]+ - ' || true; } \
        | sed -E 's/^\s+[0-9]+ - //' | sort > "$dir/failed.txt"
    echo "$outputs" > "$dir/outputs"
}

reference () {
    local dir=${1:-$ROOT/build/reference}
    # The tree of the latest subtree squash commit is PHREEQC's content as
    # imported.
    local squash
    squash=$(git -C "$ROOT" log --format=%H -1 \
        --grep='^git-subtree-dir: phreeqc3$')
    [[ -n $squash ]] || { echo "No subtree squash commit found" >&2; exit 1; }
    echo "Reference: PHREEQC from commit ${squash:0:8} in $dir"
    rm -rf "$dir"; mkdir -p "$dir/source"
    git -C "$ROOT" archive "$squash" | tar -x -C "$dir/source"
    cmake -S "$dir/source" -B "$dir/build" "${CMAKE_OPTIONS[@]}" \
        > "$dir/configure.log" 2>&1
    run_tests "$dir" "$dir/build" "$dir/build"
}

current () {
    local dir=${1:-$ROOT/build/current}
    echo "Current: $ROOT in $dir"
    rm -rf "$dir"; mkdir -p "$dir"
    cmake -S "$ROOT" -B "$dir/build" "${CMAKE_OPTIONS[@]}" \
        > "$dir/configure.log" 2>&1
    run_tests "$dir" "$dir/build" "$dir/build/phreeqc3"
}

compare () {
    local a=${1:-$ROOT/build/reference} b=${2:-$ROOT/build/current} status=0
    local oa ob
    oa=$(cat "$a/outputs"); ob=$(cat "$b/outputs")
    for sub in examples mytest; do
        # Excluded: the .log files. Each test's .log is PHREEQC's screen output,
        # whose progress messages are refreshed on a timer and interleave with
        # the other messages in a timing-dependent order; its warnings and
        # errors are also written to the .out file, which is compared.
        # phreeqc.log is written by several test cases at once.
        # Ignored lines, which change from one run to the next:
        #   - the run time, "End of Run after 0.077293 Seconds.";
        #   - the lines of dashes around it, whose length follows the run time.
        # diff -I skips a difference only when all its lines match one of these;
        # everything else must be identical.
        if ! diff -r \
            -I '^End of Run after [0-9.e+-]* Seconds\.$' \
            -I '^-*$' \
            -x '*.log' \
            -x CMakeFiles -x Makefile -x cmake_install.cmake \
            -x CTestTestfile.cmake -x '*.ninja' -x Testing \
            "$oa/$sub" "$ob/$sub" > "$b/diff-$sub.txt"; then
            echo "$sub: $(grep -c -E '^(diff -r|Only in|Binary files)' \
                "$b/diff-$sub.txt") files differ (see $b/diff-$sub.txt)"
            status=1
        else
            echo "$sub: identical"
        fi
    done
    if ! diff -u "$a/failed.txt" "$b/failed.txt" > "$b/diff-failed.txt"; then
        echo "Failed tests differ (see $b/diff-failed.txt)"
        status=1
    else
        echo "Failed tests: identical" \
            "($(wc -l < "$b/failed.txt") expected failures)"
    fi
    return $status
}

case $COMMAND in
    reference) reference "$@" ;;
    current) current "$@" ;;
    compare) compare "$@" ;;
    all) reference; current; compare ;;
    *) echo "Unknown command: $COMMAND (see --help)" >&2; exit 2 ;;
esac
