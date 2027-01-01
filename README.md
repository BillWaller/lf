![lf A New Lightning Fast File Finder](screenshots/lf_banner.png)


<!-- mtoc-start -->

* [lf](#lf)
  * [Download lf](#download-lf)
    * [Download the Source Code](#download-the-source-code)
      * [HTTPS](#https)
      * [SSH](#ssh)
      * [GitHub CLI](#github-cli)
  * [CMake Build System](#cmake-build-system)
  * [Makefile Build System](#makefile-build-system)
  * [Documentation](#documentation)
  * [Resolving PATH Conflicts](#resolving-path-conflicts)
  * [Install in a Custom Path](#install-in-a-custom-path)
    * [CMake Build System With Custom Path](#cmake-build-system-with-custom-path)
    * [Makefile Build System With Custom Path](#makefile-build-system-with-custom-path)
  * [Augmentation](#augmentation)
    * [Sample lf Output](#sample-lf-output)
    * [lf with Xargs](#lf-with-xargs)
    * [lf as Pick input](#lf-as-pick-input)
    * [lf with C-Menu Pick](#lf-with-c-menu-pick)
      * [lf and Pick with Rustlings Exercises](#lf-and-pick-with-rustlings-exercises)
      * [lf and Pick with Gimp](#lf-and-pick-with-gimp)
  * [lf Help](#lf-help)
  * [How can lf be so fast?](#how-can-lf-be-so-fast)
  * [What Does lf Stand For?](#what-does-lf-stand-for)
  * [File Finders - A brief Comparison of Find, fd, and lf](#file-finders---a-brief-comparison-of-find-fd-and-lf)
    * [find (GNU findutils) version 4.11.0](#find-gnu-findutils-version-4110)
    * [fd version 10.5.0](#fd-version-1050)
    * [lf version 0.3.3](#lf-version-033)
  * [Summary of The Three File Finders](#summary-of-the-three-file-finders)
  * [Why lf?](#why-lf)
  * [Benchmarks](#benchmarks)
  * [Benchmark Comparison - Set A](#benchmark-comparison---set-a)
    * [A1 - find /home/bill](#a1---find-homebill)
    * [A2 - ./lf -F -H /home/bill](#a2---lf--f--h-homebill)
    * [A3 - fd . -H -I /home/bill](#a3---fd---h--i-homebill)
  * [Benchmark Comparison - Set B](#benchmark-comparison---set-b)
    * [B1 - find /home/bill](#b1---find-homebill)
    * [B2 - ./lf -F -H /home/bill](#b2---lf--f--h-homebill)
    * [B3 - fd . -H -I /home/bill](#b3---fd---h--i-homebill)
  * [Benchmark Notes and Disclaimer](#benchmark-notes-and-disclaimer)
  * [Comparative Executable Sizes](#comparative-executable-sizes)
    * [Find](#find)
    * [fd](#fd)
  * [Known Differences Between Find and Lf](#known-differences-between-find-and-lf)
  * [lf as a File System Diagnostic](#lf-as-a-file-system-diagnostic)
  * [For Advanced Developers](#for-advanced-developers)
    * [lf Memory and Thread Safety](#lf-memory-and-thread-safety)
    * [-fsanitize=thread and -fsanitize=address](#-fsanitizethread-and--fsanitizeaddress)
    * [Valgrind and Helgrind](#valgrind-and-helgrind)
    * [Helgrind Condensed Format](#helgrind-condensed-format)
    * [Logging](#logging)
    * [Build Shortcuts](#build-shortcuts)
  * [Limitations](#limitations)

<!-- mtoc-end -->

# lf

---
## Download lf

### Download the Source Code

#### HTTPS

```bash
https://github.com/BillWaller/lf.git
```

#### SSH

```bash
git@github.com:BillWaller/lf.git
```

#### GitHub CLI

```bash
gh repo clone BillWaller/lf
```

---
## CMake Build System

Change to the source directory, lf/src, and type:

```bash
./cmake.sh
```

Still in the lf/src directory, type:

```bash
sudo ./cmake.sh install
```

---
## Makefile Build System

Change to the source directory, lf/src, and type:

```bash
make
```

Still in the lf/src directory, type:

```bash
    sudo make install
```

---
## Documentation

- [lf manual page](docs/lf.1.md)
- [timer manual page](docs/timer.1.md)
- [merge_ls_colors manual page](docs/merge_ls_colors.1.md)

---
## Resolving PATH Conflicts

If you get a message that lf, timer, and/or lf.1.gz are not "first in PATH", this is normal, and indicates that an older file with the same name is already in your PATH, preceding the file you are installing. To prevent the older file from being found first in the search order, answer "y" when the installer asks if it can delete the older file. Once the older file is removed, a message confirming that the new file is "ok", means it will be the first found.

```bash
    /home/user/menuapp/bin/lf not first in PATH
    May I delete /home/usr/menuapp/bin/lf? (y/n)->y
    /usr/local/bin/lf ok
```

---
## Install in a Custom Path

To install lf in a custom path, such as $HOME/.local/bin, execute cmake.sh
  with that path as the argument. For example:

### CMake Build System With Custom Path

```bash
    sudo ./cmake.sh install $HOME/.local/bin
```

### Makefile Build System With Custom Path

```bash
    sudo make install PREFIX=$HOME/.local/bin
```

---
## Augmentation

For shell scripting, it is strongly recommended that you augment lf with xargs, an application that builds and executes command lines from standard input. See:

```bash
man xargs.
```

Usage:

```bash
lf [option ...] [path] | xargs [option ...] [command] [initial-argument ...]
```

---
### Sample lf Output

Below, find and lf produce identical information, though they do look different.
Find is on the left, and lf (bordered in red) is on the right.

![find vs lf](screenshots/lf_find.png)

A simple lf command on a small subdirectory.

-CA Colorize Always (including when STDOUT is redirected)
-S  Sort alphabetically

```bash
    lf -C -S
```

![lf Screenshot](screenshots/lf_dircolors.png)

### lf with Xargs

![lf long form](screenshots/lf_dircolors2.png)

### lf as Pick input

For a tui interface, augment lf with C-Menu Pick, which allows you to select individual or multiple files from the output of lf. See:

```bash
man pick
```

### lf with C-Menu Pick

* If you have C-Menu installed, you can use pick to select files from the output of lf.

This pick command displays lf output in pick window, and a preview of each file is displayed in a separate window as you move the selector bar. When you find the file you want, press the space bar to open in your editor. This makes going through the Rustlings exercises a breeze. The following command displays all Rust source files in the exercises directory, and opens the selected file in nvim.

```bash
!pick -S "lf rustlings -L \".*exercises.*\.rs$\" -d4 -S -T9" -v -n 1 -T "Rustlings Source - Edit" -c "nvim %%"
```

#### lf and Pick with Rustlings Exercises

![lf Rustlings Exercises](screenshots/rustlings-a2.png)


#### lf and Pick with Gimp

In the C-Menu description file, main.m, the following line displays lf output in
a pick window previews each file in a separate window as you move the selector bar. To edit the file highlighted by the selector bar, press the space bar.

```bash
!pick -S "lf -S photos -d3" -v -n 1 -T "Mixed Files" -c "gimp %%"
```

![lf with pick](screenshots/View_Photos.png)

## lf Help

The following is the output of the lf help command in C-Menu View:

```bash
    lf --help
```

![lf help Screenshot](screenshots/lf_help.png)

[lf manual page](docs/lf.1.md)

## How can lf be so fast?

Some of the optimizations that make lf so fast:

* Written in C23, the latest version of the C programming language
* Vyukov lock-free MPMC ring buffer
* Atomic Compare and Switch (CAS) logic
* Spin-locks with exponential backoff
* Thread local staging and bulk enqueueing
* Lock-free Treiber stack recycles free nodes
* Demand paged virtual Arena memory management
* Thread local memory pools
* Branch prediction and CPU cache optimization

## What Does lf Stand For?

Some have suggested that lf stands for "lightweight finder", "lightning fast file finder", or "list files", while others have suggested that the name is derived from the "lock-free" structures that compose its memory model. The name is not an acronym, but rather a play on words. It is pronounced "el-eff", and it is a nod to the fact that lf is a file finder that is fast, efficient, and easy to use.

## File Finders - A brief Comparison of Find, fd, and lf

### find (GNU findutils) version 4.11.0

Considered to be the Gold standard, Find It is the most widely used file finder on the planet. It's rock-solid stability and exceptional speed for a single-threaded finder make it the top choice of millions of users worldwide. Find is a great choice when reliability, compatibility, and a full set of features is important. Literally every Unix and Linux distribution ships with find, and it is the default file finder on most systems. No matter which distribution you use, many of its scripts and utilities rely on find. This is what you call a no-brainer. You must have find installed on your system, and that is not debatable.

### fd version 10.5.0

A modern and capable alternative to find, fd is written in Rust and is designed to be fast and user-friendly. fd's command line syntax is different from find, and it is much easier to learn and use, yet it also has a rich feature set. It is a good choice for users who want a fast, multi-threaded file finder. Renowned for its incredible speed, fd is a popular choice for developers and system administrators who appreciate the time value of compute. Don't overlook one of fd's most outstanding feature, and that is its ability to ignore files and directories that are specified in .gitignore files. This makes it a good choice for developers who want to search for files in a git repository without having to worry about the files that are ignored by git.

### lf version 0.3.3

lf is a new file finder that is designed to be fast, efficient, and easy to use. It is written in C23, the latest version of the C programming language, and it uses advanced software technologies to achieve its superior speed and efficiency. lf is a good choice for users who want a fast, multi-threaded file finder that is easy to use and has a small footprint.

## Summary of The Three File Finders

At the present time, each of these three file finders is at their lowest price ever, exactly $0.00, and they come with a money-back guarantee. With very large file trees, 
it is comforting to double-check the results of one file finder with another. I
have found that all three finders are very reliable, and they will produce
identical results, assuming I don't make a mistake in the command line syntax.

So, get all three file finders and try them out for yourself. You will find that each one has its own strong points. You will be pleasantly surprised at how fast they are, and you will be able to compare their features and performance for yourself.

## Why lf?

We can't rely on the next generation of hardware to magically make our software faster. If we want more for our money, we must recapture some of our hardware investment through software performance. It's not just about how long it takes a particular program to run, but how reducing the load frees up system resources so every other program can run faster. The hardware has carried the software for too long, and it's time for the software to carry the hardware. 

We saw an opportunity using landmark C23 tools, to create a file finder that is ten times faster than find and three times faster than fd. That was the easy part. Because the competition is so good, it had to be easy to use, reliable, and useful. And because SSD's are no longer cheap, it is Just as important that it is small, and not just small, but ultra-small. We wanted a file finder so small it could be easily installed on any system, and would consume minimal disk space and memory. If we could do that while retaining a comprehensive feature set, we knew it would be a winner. We concentrated on building and streamlining rock-solid core-logic, packed in the most advanced software technologies, and optimized it to be extremely performant.

At the present time, lf conspicuously does not have an ignore files feature, and it's not because we don't think it's a good feature. We simply haven't settled on an implementation design, and there are several ways we can go. We expect to add an ignore files in the not too distant future, but we will choose right over fast. In the meantime, there is certainly nothing wrong with fd if you need an ignore files feature. fd's ignore files feature is a well-designed and widely used implementation.

lf provides an extremely useful and unique feature, the ability check for and report cyclic symbolic links while traversing directories, with barely any impact on performance. If you have ever had a cyclic symbolic link in your directory tree, you know how frustrating it can be to have a file finder get stuck in an infinite loop. Cyclic symbolic links are a common problem, and they can be difficult to detect. If you want a file finder that can perform a complete and thorough scan of your directory tree, reporting not only links to nowhere, but cyclic symbolic links as well, then you will want lf.

------------------------------------------------

## Benchmarks

Always take benchmarks with a grain of salt. The results can vary depending on the hardware, operating system, and other factors. The following benchmarks were run on a Linux system with a 16 × Intel® Xeon® CPU E5-2670 0 @ 2.60GHz with 32 GiB of RAM and an Intel Optane NVMEe drive.


## Benchmark Comparison - Set A


| Run | Command               | Centiseconds | CPU% | Memory | Faults | Files   |
| --- | --------------------- | -----------: | ---: | ------ | -----: | ------- |
| A1  | find /home/bill       | 86           | 99   | 35,108 | 12,116 | 451,127 |
| A3  | fd . -H -I /home/bill | 28           | 567  | 46,828 | 13,412 | 451,126 |
| A2  | lf -F -H /home/bill   | 7            | 1038 | 62,348 | 998    | 451,126 |


### A1 - find /home/bill

0.40user 0.45system 0:00.86elapsed 99%CPU (0avgtext+0avgdata 35108maxresident)k
0inputs+0outputs (0major+12116minor)pagefaults 0swaps
found 451127 files

### A2 - ./lf -F -H /home/bill

0.19user 0.59system 0:00.07elapsed 1038%CPU (0avgtext+0avgdata 62348maxresident)k
0inputs+0outputs (0major+998minor)pagefaults 0swaps
expected 451126 files, found 451126 files

### A3 - fd . -H -I /home/bill

0.93user 0.67system 0:00.28elapsed 567%CPU (0avgtext+0avgdata 46828maxresident)k
0inputs+0outputs (0major+13412minor)pagefaults 0swaps
expected 451126 files, found 451126 files

## Benchmark Comparison - Set B

This second set demonstrates the variability that should be expected when running
benchmarks on a multi-tasking operating system. The results are similar to the first set, but the times are slightly different. This is due to the fact that the operating system is running other processes in the background, which can affect performance measurement.


| Run | Command               | Centiseconds | CPU% | Memory | Faults | Files   |
| --- | --------------------- | -----------: | ---: | -----: | -----: | ------- |
| B1  | find /home/bill       | 75          | 99   | 35,244 | 12,231 | 456,485 |
| B3  | fd . -H -I /home/bill | 24          | 582  | 50,404 | 12,931 | 456,484 |
| B2  | lf -F -H /home/bill   | 6           | 1028 | 62,472 | 966    | 456,484 |


### B1 - find /home/bill

0.34user 0.40system 0:00.75elapsed 99%CPU (0avgtext+0avgdata 35244maxresident)k
0inputs+0outputs (0major+12231minor)pagefaults 0swaps
found 456485 files

### B2 - ./lf -F -H /home/bill

0.17user 0.53system 0:00.06elapsed 1028%CPU (0avgtext+0avgdata 62472maxresident)k
0inputs+0outputs (0major+966minor)pagefaults 0swaps
expected 456484 files, found 456484 files

### B3 - fd . -H -I /home/bill

0.80user 0.59system 0:00.24elapsed 582%CPU (0avgtext+0avgdata 50404maxresident)k
0inputs+0outputs (0major+12931minor)pagefaults 0swaps
expected 456484 files, found 456484 files

---

## Benchmark Notes and Disclaimer

1\. find counts the root directory as a file, while fd and lf do not. This
accounts for the one-file difference in the file counts. This is not necessarily
an error. Just subtract 1 from the find count to get an accurate result.

2\. By default, fd ignores errors, while find and lf report errors to stderr so that they do not get mixed in with normal output on stdout. A permission denied error, for example,  means that the user running the command does not have permission to access the directory. This is helpful information for the user, as it indicates that there may be files in that directory that are not being counted.

3\. We now use centiseconds (hundredths of a second) as the unit of time measurement for the benchmarks. That's because we used /bin/time, which reports elapsed time in centiseconds. In earlier benchmarks, we used milliseconds because centiseconds sounds odd, but we concluded that sounding odd was better than implying more precision than we actually had.

4\. fd was run after lf, just in case there was some caching effect, but
it didn't seem to make much difference.

5\. These benchmarks were run with the script, benchlf, located in lf/src. It is a simple shell script that runs the three file finders in sequence and reports the results. It is not a rigorous benchmark, but it is sufficient to demonstrate the relative performance of the three file finders.

## Comparative Executable Sizes


| Binary | Size in Bytes | Notes    |
| ------ | ------------: | -------- |
| find   | 221,480       | stripped |
| fd     | 3,644,336     | stripped |
| lf     | 75,456        | stripped |


### Find

The find executable is more than three times the size of lf. That is neither
objectionable nor surprising, given the incredibly generous feature set of find.

### fd

This is the one thing about fd that is a little surprising. Notice that the fd executable is roughly 60 times that of lf. That is a significant difference in size, ~and it is a testament to the efficiency of the lf implementation~ \[sic_\]. I struck the second part of that sentence for fear someone might not realize it was tongue-in-cheek. However, the first part is true. The size differential here has nothing to do with programmer skill or coding efficiency. It's simply because fd was written in Rust and lf was written in C.

Don't get me wrong. I read the Rust book and worked all of the Rustlings exercises more than once. I have written several programs from scratch in Rust. Rust is a great language, but in its present state, it is not ideal for low-level system engineering applications such as file finders. One needs only to extrapolate the size of a Linux Kernel written in Rust to see that.

## Known Differences Between Find and Lf

The following is actual output from find and lf on a small directory tree.
Notice in test cases that the lf output is identical to the find output, except
in cases 5 and 6, where lf reports the cyclic symbolic links, loop_a and loop_b,
while find does not. We will not attempt to analyze the apparent discrepancy in
the find implementation, nor will we imitate it. loop_a and loop_b are cyclic
symbolic links and lf reports them as such, while find does not. We think you
will find that useful, if not comforting.

```
1. . -mindepth 1 -xtype f                 | 1. -xf
./link_to_file                            | link_to_file
./link_to_link_to_file                    | link_to_link_to_file
./real_dir/nested_file                    | real_dir/nested_file
./real_file                               | real_file
----------------------------------------- | -----------------------
2. . -mindepth 1 -xtype d                 | 2. -xd
./link_to_dir                             | link_to_dir/
./real_dir                                | real_dir/
----------------------------------------- | -----------------------
3. . -mindepth 1 -xtype l                 | 3. -xl
./broken_link                             | broken_link
./loop_a                                  | loop_a
./loop_b                                  | loop_b
----------------------------------------- | -----------------------
4. . -mindepth 1 ( -xtype f -o -xtype d ) | 4. -xfd
./link_to_dir                             | link_to_dir/
./link_to_file                            | link_to_file
./link_to_link_to_file                    | link_to_link_to_file
./real_dir                                | real_dir/
./real_dir/nested_file                    | real_dir/nested_file
./real_file                               | real_file
----------------------------------------- | -----------------------
5. -L . -mindepth 1 -type l               | 5. -L -tl
./broken_link                             | broken_link
                                          | loop_a
                                          | loop_b
----------------------------------------- | -----------------------
6. -L . -mindepth 1 -xtype l              | 6. -L -xl
./broken_link                             | broken_link
./link_to_dir                             | link_to_dir/
./link_to_file                            | link_to_file
./link_to_link_to_file                    | link_to_link_to_file
                                          | loop_a
                                          | loop_b
----------------------------------------- | -----------------------
```

## lf as a File System Diagnostic

The lf -D option is a powerful tool for diagnosing file system issues. It has 14
different arguments that can be used to analyze performance and find problems.
For example, if you want a list of all broken symbolic links in a directory tree, you would use -DBO, which can be read as, Display (-D), Broken Links (B), and Only (O).
To get a list of all cyclic symbolic links, you would use -DYO. The Y means
report cyclic symbolic links. You can also use multiple arguments with -D, such
as -DBYO to display broken and cyclic symbolic links. 

![lf as a File System Diagnostic](screenshots/lf_fs_diag.png)

## For Advanced Developers

- To build a Debug variant, toggle the build flag: 

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug
```


### lf Memory and Thread Safety

If you want to contribute code to lf, you must certify that your patches have been applied to the appropriate lf branch, and that you have successfully tested the merged code with -fsanitize=thread and -fsanitize=address. This is to ensure that the code is free of memory leaks and race conditions.

### -fsanitize=thread and -fsanitize=address

The gold standard for determining if a C program has concurrency conflicts is to run the code after compilation with -fsanitize=thread and -fsanitize=address, as these tools are aware of compiler and runtime internals.

* To run with -fsanitize=thread or -fsanitize=address, edit lf/src/cmake.sh, change the build type to "Debug" and uncomment the appropriate line.

```bash
EXTRA="-DFSANITIZE_THREAD=ON"
# EXTRA="-DFSANITIZE_ADDRESS=ON"
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON $EXTRA
cmake --build build
```

then:

```bash
    ./lf -H
```

If there are concurrency conflicts, you will see a report of the errors.

### Valgrind and Helgrind

- To run Valgrind:

```bash
cmake --build build --target valgrind
```

- To run helgrind:

```bash
cmake --build build --target helgrind
```

After running Helgrind, you will find the output in src/helgrind/helgrind.out.

### Helgrind Condensed Format

Because the Helgrind report is notoriously voluminous, circuitous, and difficult to read, we have provided our Condensed Format Helgrind Report with lf. After running Helgrind, chdir to the lf/src/helgrind directory and run the following command:

```bash
    ./fmt_helgrind.sh
```

This script takes the native Helgrind output, often 10s of pages, and condenses it into a concise and readable format. The Condensed Format includes a convenient cross reference of conflicts and matching numbered code lines.

The script creates a sequentially numbered report named helgrind_s[n].out in the src/Helgrind directory and make backup copies of lf.c and lf.h as lf_[n].c and lf_[n].h respectively. This is helpful in the event that modifications break lf and the developer needs to revert to a previous iteration.


```
Helgrind, a thread error detector
Copyright (C) 2007-2026, and GNU GPL'd, by OpenWorks LLP et al.
Using Valgrind-3.29.0.GIT and LibVEX; rerun with -h for copyright info
Command: ./lf4 -H
2026-11-26T23:17:34Z Condensed Format by Bill Waller

Helgrind Condensed Format - Cross Reference

line_no errors Conflicts
------- ------ -------------------------------------------------
   995r      2  1011w
  1011w      8  1011w  995r
  1078w    123  1078w 1206r 1211r 1213r 1214r 1225r 1238r 1261r 1268r 1392r
  1092w      3  1134r
  1093w     11  1123r 1135w
  1123r      8  1093w
  1134r      3  1092w
  1135w      3  1093w
  1206r      3  1078w
  1211r      3  1078w
  1213r      1  1078w
  1214r      1  1078w
  1225r     12  1078w
  1238r      2  1078w
  1261r      5  1078w
  1268r      3  1078w
  1392r      3  1078w
        ------ 
total      194 (2 x 97) 
```

### Logging

![lf3 logging](screenshots/lf_log.png)

Above is a screenshot of an lf debugging log in view. Notice that it uses a "Coders Timestamp" instead of the usual ISO_8601 timestamp. The Coders Timestamp is a pair of 64-bit integers that represent the number of milliseconds, microseconds, and nanoseconds elapsed since the program was started as well as an interval timer to track time between log entries. It is used for high-resolution timing and logging in lf, and it provides a far more precise measure of time than the standard ISO_8601 format. Most importantly, it contains meaningful information for developers who are debugging and profiling the performance of lf.

***NOTE:*** Each thread has it's own interval timer, so the Coders Timestamp is not a global timer. It is a per-thread timer that is used to track the time between log entries for each thread. This allows developers to see how long each thread is taking to execute, and to identify any threads that are taking longer than expected. The Coders Timestamp is a valuable tool for debugging and profiling the performance of lf, and it can help developers optimize their code for maximum performance.

### Build Shortcuts

Note: You can build lf with a simple compile command such as:

```bash
clang -std=c23 lf.c -o lf
```

or

```bash
cc -std=gnu2y lf.c -o lf
```

However, you wont get the benefits of the CMake build system, such as easy configuration, dependency management, cross-platform support, integrated Valgrind and Helgrind actions, and language support.

The CMake build creates a file in the lf/src directory named compile_commands.json which is used by many IDEs and code editors to provide code completion, navigation, and other features. And, you can also use the CMake build system to generate project files for your IDE or code editor, so that you can use its built-in build and run features.

Therefore, it is recommended to use CMake for building lf, at least initially.
Once the compile_commands.json file is generated, you can use your favorite IDE
or code editor to build and run lf, and to debug and profile it. 

## Limitations

The restriction of ~10 million files has been removed.

```
lf - A lightning fast, lock-free, multi-threaded file finder for linux
Copyright © Bill Waller 2025, 2026
MIT License
billxwaller@gmail.com
7t5v3xbwlf
```
