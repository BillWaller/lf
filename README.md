![lf A New Lightning Fast File Finder](screenshots/lf_banner.png)

# lf

Moore's Law has hit a wall, and the days of exponential CPU performance growth are over. Nevertheless, consumers still expect performance improvements with each new product generation. Will you be the developer who delivers the performance they want? In the past, you could benefit from rapidly evolving hardware and capitalize on the illusion that your software was delivering the performance, but those days are rapidly coming to an end. You can still get massive performance gains, but consumer competition from Hyper-scale data centers has driven costs through the roof.

Most users don't care about the number of cores in the CPU, the clock speed, or the number of lines of code, but they do want responsiveness. Press the button. Get the answer immediately, like a light switch. Electricity travels at nearly the speed of light, right? So, why should it take a quarter of a second to find a file. The users are right.

Over the past 30 years, developers have understandably been more concerned with completing development projects on time and within budget than with performance. One prominent industry spokesman even said, "Don't waste time doing anything to make your code faster. The next generation of hardware will take care of that." And, he was right. Developers were using inherently low performance languages like Java, Python, and C# to deliver applications as quickly as possible. Fast forward to 2026, and layer after layer of bloatware is taking a toll on overall system performance. That's why the big data centers, those whose profitability depends on the value of compute are using $10,000 GPUs and redesigning their applications in C and C++ to reclaim the value of their investment in hardware.

It's not the time saved in a single operation, but the cumulative time of perhaps hundreds, thousands, or millions of operations over the course of a day, week, or month. Because a file finder is a core component of applications that deal with large numbers of files, and most do, even if your large file system application is blindingly fast, its performance is capped by the rate of file discovery and filtering by the finder. lf is three to ten times faster than its mainstream competitors, and it is the foundational component that can give your application an astonishing competitive edge.

How do we do it? With the current state of processor technology, the only dependable way to get significant gains in performance is to use more cores, and that means the software has to be specifically designed to take advantage of multiple concurrent threads. That can be notoriously difficult, but lf takes care of it for you. lf is a multi-threaded file finder that leverages multi-core processors to provide lightning fast file discovery and filtering, unleashing your application's spectacular performance.

lf is a high performance file finder that can be used to generate file lists for pick, shell pipelines, or custom scripts. lf is comparable to the popular find command, but much easier to use and ridiculously fast.

lf is easily ten times faster than find, and, three times as fast as fd, and it handles huge directories with ease. lf can be used to find files based on extended regular expressions, name, type, date, size, and other attributes, making it a powerful tool for file discovery and filtering. lf emits error messages, including cyclic links to the standard error device so you won't be wondering why your files are missing. As a single binary file, lf is easy to install and use.

![lf help Screenshot](screenshots/lf.help.png)


## What Does lf Stand For?

Some have suggested that lf stands for "lightweight finder", "lightning fast file finder", or "list files", while others have suggested that the name is derived from the "lock-free" structures that compose its memory model. The name is not an acronym, but rather a play on words. It is pronounced "el-eff", and it is a nod to the fact that lf is a file finder that is fast, efficient, and easy to use.

## Implementation

Why is lf so fast? 

* Vyukov lock free multi-producer, multi-consumer ring buffer
* Spin lock thread synchronization
* Adaptive backoff to mitigate high thread contention
* Treiber stack free node allocator
* Staging and bulk enqueueing to reduce CAS operations 
* Arena memory allocation
* Modern C23 language features

## File Finder Comparative Benchmark

Below is the actual output of timings for find, fd, and lf on a directory with
465,412 files. The directory is /home/bill, and it contains a mix of files and directories. The timings were done on a Linux system with a 16 x Intel® Xeon® E5-2670 @ 2.6GHz, 32GB of RAM, and an NVMe SSD.

# File Finder Benchmarks - November 22, 2026

* find (GNU findutils) version 4.11.0
* fd                   version 10.5.0
* lf                   version 0.3.3


------------------------------------------------
### find /home/bill

0.34user 0.40system 0:00.74elapsed 99%CPU (0avgtext+0avgdata 35260maxresident)k
0inputs+0outputs (0major+11971minor)pagefaults 0swaps
found 451902 files

------------------------------------------------
### fd . -H -I /home/bill

0.78user 0.56system 0:00.19elapsed 702%CPU (0avgtext+0avgdata 59036maxresident)k
0inputs+0outputs (0major+14035minor)pagefaults 0swaps
expected 451901 files, found 451901 files

------------------------------------------------
### ./lf -H -T 14 /home/bill

0.21user 0.52system 0:00.06elapsed 1135%CPU (0avgtext+0avgdata 62720maxresident)k
0inputs+0outputs (0major+1097minor)pagefaults 0swaps
expected 451901 files, found 451901 files

---
### Summary:


| Command               | Milliseconds | CPU% | Memory | Faults | Files   |
| --------------------- | ------------ | ---- | ------ | ------ | ------- |
| find /home/bill       | 740          | 99   | 35,260 | 11,971 | 451,902 |
| fd . -H -I /home/bill | 190          | 702  | 59,036 | 14,035 | 451,901 |
| lf -H /home/bill      | 60           | 1135 | 62,720 | 1,097  | 541,901 |



| Binary | Size in Bytes | Notes                    |
| ------ | ------------- | ------------------------ |
| find   | 221,480       | stripped |
| fd     | 3,644,336     | stripped                 |
| lf     | 59,056        | stripped                 |


#### Executable Size - find vs lf

The find executable is more than three times the size of lf. That is not
surprising, given the incredibly generous feature set of find and the era in
which it was written.

fd is more than 60 times the size of lf. That is a significant difference in size, ~and it is a testament to the efficiency of the lf implementation~ [sic]. [snicker] I had to strike that because someone might not realize it was tongue-in-cheek. While the code in lf is clean and well organized, no amount of disparity in design efficiency could account for such a staggering difference in executable size.

So, why is the fd executable so much larger? fd is written in Rust, while lf was written in C. When asked about this, Linus Torvalds said that the Rust compiler is not as efficient as the C compiler. The Rust compiler generates a lot of code that is not needed, and it does not optimize the code as well as the C compiler. The result is a much larger executable.

Don't get me wrong. I like Rust a lot. I have been using it for a while, and I think it is a great language. But, I have to agree with Linus. The Rust compiler is not as efficient as the C compiler, and that is reflected in the size of the executables.

I almost decided to write C-Menu in Rust, but I was astonished at the size of
the executables. For utility programs, nothing comes close to C and C++ for performance and efficiency, and C is superior for system engineering.

### Notes

NOTE 1: find counts the root directory as a file, while fd and lf do not. This
accounts for the one-file difference in the file counts. This is not necessarily
an error. Just subtract 1 from the find count to get an accurate result.

NOTE 2: By default, fd ignores errors, while find and lf report errors to stderr so that they do not get mixed in with normal output on stdout. A permission denied error, for example,  means that the user running the command does not have permission to access the directory. This is helpful information for the user, as it indicates that there may be files in that directory that are not being counted.


## Building lf

---

Initial build:

Change to the source directory, lf/src, and:

1. Generate the Build system inside the "build" folder.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
```

2. Compile the project

```bash
cmake --build build
```

3. Install the binaries (Default prefix is /usr/local)

```bash
sudo cmake --install build
```

---

- To install lf in a custom path (the PREFIX variable from your Makefile), swap step 1 with:

```bash
    cmake -B build -DCMAKE_INSTALL_PREFIX=/your/custom/path \
          -DCMAKE_BUILD_TYPE=Release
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

## lf Examples:

[lf manual page](docs/lf.1.md)

### Short format sorted

A simple lf command on a small subdirectory.

-CA Colorize Always (including when STDOUT is redirected)
-S  Sort alphabetically

```bash
    lf -CA -S work
```

![lf Screenshot](screenshots/lf_dircolors.png)

### Long format sorted

![lf long form](screenshots/lf_dircolors2.png)

### lf as Pick input

For a tui interface, augment lf with C-Menu or C-Menu pick, which allows you to select individual or multiple files from the output of lf. See:

```bash
man pick
```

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

## For Advanced Developers of lf

- To build a Debug variant, toggle the build flag: 

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug
```

---

## lf Memory and Thread Safety

If you want to contribute code to lf, you must certify that your patches have been applied to the appropriate lf branch, and that you have successfully tested the merged code with -fsanitize=thread and -fsanitize=address. This is to ensure that the code is free of memory leaks and race conditions.

## -fsanitize=thread and -fsanitize=address

The gold standard for determining if a C program has concurrency conflicts is to run the code after compilation with -fsanitize=thread and -fsanitize=address, as these tools are aware of compiler and runtime internals.

* To run with -fsanitize=thread or -fsanitize=address, edit lf/src/build.sh, change the build type to "Debug" and uncomment the appropriate line.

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

