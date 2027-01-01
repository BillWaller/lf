#!/usr/bin/env bash
set -euo pipefail

if [ -d find_test ]; then
    cd find_test
else
    mkdir -p find_test
    cd find_test
    mkdir -p real_dir
    touch real_file real_dir/nested_file
    ln -s real_file link_to_file
    ln -s link_to_file link_to_link_to_file
    ln -s real_dir link_to_dir
    ln -s nonexistent broken_link
    ln -s loop_b loop_a
    ln -s loop_a loop_b
fi
count=0
run_case() {
    count=$(($count + 1))
    echo "$count". "$*"
    ../lf "$@" | sort
    echo -----------------------
}
{
    run_case -xf
    run_case -xd
    run_case -xl
    run_case -xfd
    run_case -L -tl 2>/dev/null || true
    run_case -L -xl 2>/dev/null || true
} | awk '{printf("%s\n", $0)}'
