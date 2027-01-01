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
    find "$@" | sort
    echo -----------------------------------------
}
{
    run_case . -mindepth 1 -xtype f
    run_case . -mindepth 1 -xtype d
    run_case . -mindepth 1 -xtype l
    run_case . -mindepth 1 \( -xtype f -o -xtype d \)
    run_case -L . -mindepth 1 -type l 2>/dev/null || true
    run_case -L . -mindepth 1 -xtype l 2>/dev/null || true
} | awk '{printf("%-42s| \n", $0)}'
echo "                                          | "
echo "                                          | "
echo "                                          | "
echo "                                          | "
