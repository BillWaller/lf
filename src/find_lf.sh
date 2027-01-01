#!/usr/bin/env bash

./find_test.sh >find.out
./lf_test.sh >lf.out
paste find.out lf.out | sed 's/\t//' >find_lf.out
cat find_lf.out
