---
title: "timer"
section: 1
header: User Manuals
footer: C-Menu Version 0.2.9
author: Bill Waller
date: June 2026
---

# NAME

timer

# SYNOPSIS

Usage: timer \[-o output_file\] COMMAND

# DESCRIPTION

Useful standardized time reporting for performance analysis and benchmarking.

timer provides minimal, but useful time reporting for performance analysis and benchmarking. It doesn't do anything that GNU and BSD time don't, but it simplifies usage by producing usable output by default. Its output is easy to read and parse, it reports time in milliseconds, and it shows context switches by default. The user gets repeatable, standardized output without having to remember and specify a complicated custom format string. This makes timer ideal for "on-the-fly" performance tuning and benchmarking modern applications.

In addition, because timer's source code is small, simple, easy to read and understand, and modify, it is an ideal resource, as a starting point, for developing custom timer implementations.

# WHY TIMER?

Why not use a shell script to wrap GNU/BSD time? Because timer is a single executable, it can be used in scripts and makefiles without having to worry about the shell's quoting rules, and it can be used in pipelines without having to worry about the shell's buffering behavior.

GNU time and BSD time are feature rich implementations conforming to the POSIX standard for time and resource usage reporting, but their default behavior is not ideal for analyzing and benchmarking modern applications. GNU/BSD/UNIX time's output is somewhat difficult to read and parse, and it reports time in centiseconds, which is inadequate for modern programs. Accordingly it generally requires a custom format string to produce usable output.

It was actually faster to write timer in c, than to figure out the correct quoting rules for the shell, and to recall the correct format string for GNU/BSD time.

# OPTIONS

-o  Output file

# SAMPLE OUTPUT

```text
real 0.002s, user 0.000s, sys  0.002s, cpu 97.2%
maxrss 5160 KB, minflt 171, majflt 0, nvcsw 1, nivcsw 0
```

# STATISTICS REPORTED BY TIMER

```text
  real - elapsed (wall clock) time in seconds
  user - time executing user instructions in seconds
   sys - time executing kernel instructions in seconds
   cpu - sum of run times for all cpus in percent
maxrss - maximum memory resident set size in kilobytes
minflt - minor page faults
majflt - major page faults
 nvcsw - voluntary context switches
nivcsw - involuntary context switches
```

# STATISTICS NOT REPORTED BY TIMER

```
- signals received
- socket messages sent and received
- swaps
- file system inputs and outputs
- average resident set size of the process
- average size of the process's unshared data area
- average size of the process's unshared stack area
- average size of the process's unshared text area
- page size
- command name and arguments
- exit status
```

# OPTIONS NOT SUPPORTED BY TIMER

```
-f format, --format=format
-p, --portability
-a, --append
-v, --verbose
-q, --quiet
```

# REPORTING BUGS

Report bugs to <billxwaller@gmail.com>.

# COPYRIGHT

```
C-Menu - A User Interface Toolkit
Copyright © Bill Waller 2025, 2026
MIT License
billxwaller@gmail.com
7t5x0xbwlf
```

# LICENSE

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to use,
copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the
Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

# SEE ALSO

C-Menu Menu, Form, Pick, View, RSH, C-Keys, and lfl;

