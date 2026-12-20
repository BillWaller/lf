#!/usr/bin/awk -f
# helgrind.awk
# an AWK script to reformat helgrind output
# lf - A lightning fast, lock-free, multi-threaded file finder for linux
# Copyright © Bill Waller 2025, 2026
# MIT License
# billxwaller@gmail.com
# 7t5v3xbwlf


BEGIN {
    c_context = 0
    t_errors = 0
    rc = getline
    while (rc) {
        read = " "
        write = " "
        if ($1 == "read")
            read = r
        else if ($1 == "write")
            write = w
        else
            break
        a_verb = $1
        a_size = $2
        a_addr = $3
        a_thrd = $4
        rc = getline
        if (rc == 0) {
            break
        }
        a_by_addr = $1
        a_fn   = $2
        a_ln = $3
        rc = getline
        if (rc != 0 && $1 != "read" && $1 != "write") {
            break
        }
        b_verb = $1
        b_size = $2
        b_addr = ""
        b_thrd = $3
        rc = getline
        if (rc == 0) {
            break
        }
        b_by_addr = $1
        b_fn = $2 
        b_ln = $3
        c_context += 1
        c_errors = ""
        rc = getline
        if (rc != 0) {
            if ($2 != "errors") {
                continue
            }
            c_errors = $1
            c_context = $5
            if (c_errors != "") {
                printf("%s%s %05s %6s %-6s %4s %8s %7s %-30s %3s %5s\n", read, write, c_context, c_errors, a_verb, a_size, a_addr, a_by_addr, a_fn, a_thrd, a_ln)
                printf("%s%s %05s %6s %-6s %4s %8s %7s %-30s %3s %5s\n", read, write, c_context, c_errors, b_verb, a_size, a_addr, b_by_addr, b_fn, b_thrd, b_ln)
                t_errors+= c_errors
            }
        }
        rc = getline
    }
    printf("      ------\n");
    printf("      %6s total errors\n", t_errors);
}
