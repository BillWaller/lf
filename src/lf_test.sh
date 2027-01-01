#!/usr/bin/env bash
set -euo pipefail

# currdir=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# if [ "$currdir" != "$LF_SRC" ]; then
#     echo "Error: This script must be run from the src directory of the LF_SRC
#     repository."
#     exit 1
# fi
#
#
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
run_case() {
    echo "=== $* ==="
    echo ../lf "$@"
    ../lf "$@"
}

# 1. Default (-P): -xtype dereferences symlinks; broken/cyclic fall back to 'l'
# echo run_case . -mindepth 1 -xtype f
echo run_case -xf
run_case -xf

exit 0
run_case . -mindepth 1 -xtype d
run_case . -mindepth 1 -xtype l

# 2. Combined masks (mirrors lf's multi-bit mask: e.g. -xtype f,d)
run_case . -mindepth 1 \( -xtype f -o -xtype d \)

# 3. Follow mode (-L): -type and -xtype swap behaviors
run_case -L . -mindepth 1 -type l 2>/dev/null || true
run_case -L . -mindepth 1 -xtype l 2>/dev/null || true
