#!/usr/bin/awk -f
# helgrind.awk
# Bill Waller 2026
# an AWK script to reformat helgrind output
# lf - A lightning fast, lock-free, multi-threaded file finder for linux
# Copyright © Bill Waller 2025, 2026
# MIT License
# billxwaller@gmail.com
# 7t5v3xbwlf


BEGIN {
    printf("Conflicts\n")
    printf("-------------------------------------------------")
    p_ln_no = 0
    rc = getline
    while (rc) {
        if ($0 == "") {
            break
        }
        ln_no = $1
        c_ln_no = $2
        if (ln_no == p_ln_no) {
            printf("%6s", c_ln_no)
        }
        else {
            printf("\n%6s", c_ln_no)
        }
        p_ln_no = ln_no
        rc = getline
    }
    if (rc != 0 && p_ln_no != 0) {
        if (ln_no == p_ln_no) {
            printf("%6s", c_ln_no)
        }
        else {
            printf("\n%6s", c_ln_no)
        }
    }
}
