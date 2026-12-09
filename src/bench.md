# File Finder Benchmarks


## find /home/bill

0.36user 0.50system 0:00.87elapsed 99%CPU (0avgtext+0avgdata 35164maxresident)k
0inputs+0outputs (0major+11926minor)pagefaults 0swaps
found 450054 files

------------------------------------------------

## ./lf -F -H /home/bill

0.18user 0.60system 0:00.07elapsed 1048%CPU (0avgtext+0avgdata 62476maxresident)k
0inputs+0outputs (0major+975minor)pagefaults 0swaps
expected 450053 files, found 450053 files

------------------------------------------------

## fd . -H -I /home/bill

0.89user 0.71system 0:00.28elapsed 562%CPU (0avgtext+0avgdata 48216maxresident)k
0inputs+0outputs (0major+13691minor)pagefaults 0swaps
expected 450053 files, found 450053 files


