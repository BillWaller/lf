---
title: "lf"
section: 1
header: User Manuals
footer: C-Menu Version 0.2.9
author: Bill Waller
license: MIT
date: June 2026
---

# NAME

lf - lightning find

# SYNOPSIS

Usage: lf [-ciLSR?V] [-C[ANT]] [-F[ANT]] [-T threads] [-a time] [-b time]
            [-d number] [-H[o]] [-p sgrwx] [-s size] [-t pcdbflsu]
            [-u user name] [-x bool] [-r regex] [-e regex] [-l IE4YNDATSLZX]
            [-D CIE4YNDAOTSLZX] [--use_colors[=ANT]] [--count]
            [--fast_output[=ANT]] [--nthreads=threads] [--after=time]
            [--before=time] [--max_depth=number] [--include_hidden[=o]]
            [--ignore_case] [--follow_links] [--include_perms=sgrwx]
            [--file_size_min=size] [--include_types=pcdbflsu] [--user=user
            name] [--xdev=bool] [--re=regex] [--ere=regex] [--sort]
            [--sort_reverse] [--file_log=IE4YNDATSLZX]
            [--disp_log=CIE4YNDAOTSLZX] [--help] [--usage] [--version]
            [DIRECTORY]

# DESCRIPTION

lf recursively reads directories, listing files that match the specified criteria.

Processing is concurrent on systems with multi-threading support, resulting in
significant performance improvements when searching large directory trees.

lf is easy to use, with a simple and intuitive command-line interface,
providing a variety of options for customizing the search criteria.

# OPTIONS

A space after short options is optional. For example, -s10M and -s 10M are both valid.

Mandatory or optional arguments to long options are also mandatory or optional
for any corresponding short options.

lf options are letters or words preceded by a single or double dash, respectively. Some options have arguments, such as:

```bash
    lf -a 2026-10-08T22:35:00
```

Letter options without arguments may be ganged together, while option arguments must be followed by a delimiting space. For example, -H -S -R may be specified as:

```bash
    lf -HSR,
``` 

If the "o" argument to "H" is specified, it must be followed by a space

```bash
    lf -Ho -SR
```   

# GENERAL OPTIONS

-C  --colors

    Use -C to enable colorized output. By default, lf colorizes output to a terminal device, and does not colorize output to non-terminal devices.

    If you want to embed ANSI SGR color codes in output to a file or pipe, specify
    -CA.

    If output is to a terminal device, and you don't want colorized output,
    specify -CN.

    The arguments to the -C option are:

    A always use colorized output.
    N never use colorized output
    T use colorized output only when output is to a terminal (default)

-c --count

    Use -c to count the number of files that match the specified criteria.

-F --fast_output

    By default, lf uses fast output when connected to a terminal or file,
    and disables fast output when connected to pipes or sockets. This option
    allows the user to override the default behavior.

    Piping fast output to /usr/bin/wc is generally safe and will not result in
    lost or corrupted output. When piping lf output into /usr/bin/wc, the user may
    want to use the following command:

    lf -F | /usr/bin/wc

    This typically results in a marginal performance improvement.

    Conversely, wwhen connected to a slow terminal, the user may want
    to disable fast output to avoid lost or corrupted output.

    lf -FN /tmp

    A - always use fast output, even when connected to a slow terminal or pipe.
    N - never use fast output, even when connected to a fast terminal or pipe.

-T, --nthreads=Number of threads to use for searching

    By default, lf queries the operating system to determine the number of
    threads available and uses a reasonable value, reserving a percentage,
    typically 40% if the "-S" (sort) option has been specified, or 25%
    otherwise.

    The user may also specify the number of threads to use with the -T option.
    For example, if your system has 16 threads available, and you want to use
    8 threads, you would use -T8. That would leave 8 threads available for
    other processes. On larger system, the user may want to use a smaller
    percentage of threads. For example, on a system with 64 threads, the user
    may want to use only 16 threads, leaving 48 threads available for other
    processes. That's because there is a point of diminishing returns when using more threads, and the user may want to reserve threads for other processes. The user may also want to use the -T option to limit the number of threads when using lf in a pipeline, thus reserving threads for the downstream commands.

# A NOTE ON TIME

Recent upgrades to lf have incorporated a very powerful, yet easy-to-use and intuitive methods for specifying date-time ranges and file event types. These options are new, but undergoing rigorous testing. If you encounter any problems, please report them to Bill Waller on GitHub or by email at billxwaller@gmail.com. 

# EXPRESSING DATE-RANGES

A date-time argument is expressed in ISO 8601 format.

Examples of date-time formats include:

    YYYY-MM-DDTHH:MM:SS, YYYY-MM-DD, or HH:MM:SS

A date-time delta, the difference between the current local time and the time to be used for comparison, is expressed as one or more numbers followed by a unit of time. 

The units of time are:

    y - years
    mo - months
    d - days
    h - hours
    m - minutes
    s - seconds

Examples of date-time deltas include:

    1y, 2mo, 3d, 4h, 5m, 6s

Internally, the date-time delta is subtracted from the current local time according to the rules of the Gregorian calendar to determine the target date-time to be used for comparison. If you run lf with the -DC option (-D displays the output, and C displays the configuration settings), you will see that a date-time delta of 1mo is not equivalent to a date-time delta of 30d. Instead, it is calculated as the current date minus 1 month, which may be 28, 29, 30, or 31 days depending on the current month and year. Similarly, a date-time of 1y is calculated as the current date minus 1 year, which may be 365 or 366 days depending on the occurrence of leap years.

# FILE EVENT TYPES

File event types are expressed as a single letter immediately following the
date-time or date-time delta. If no event type is specified, the date-time of the last file modification is used. The file event types are:

    A - access time
    B - birth time
    C - change time
    M - modification time

Examples of file event types include:

    2026-10-08T22:35:00A, 2026-10-08B, 22:35:00C

NOTE ABOUT BIRTH DATE: Birth date is not supported on some file system. Reading the find manual page, "If you try to use the birth time of a reference file, and the birth time cannot be determined, a fatal error message results." That may be an abundance of caution by the find developers to avoid an apparent, but flawed deterministic result. In other words, "If we aren't sure about the entire body of information, we will abandon any attempt to present it." While the find developers are extremely competent and as wise as they are, I feel compelled to point out that there are situations in which birth time of files for which it is available, can be useful. Aborting the program upon encountering an error, deprives the user of whatever potentially useful information that might still be gleaned is like throwing the baby out with the bath water, so to speak. Accordingly, we decided let lf run, exclude the files that don't support birth time, and issue error messages to standard output informing the user of files with deficient or defective metadata. We decided to give our users the information we can gather, along with specific notifications when the information is not available.

# DATE-TIME OPTIONS

-a, --after     (newer than) list files for which the specified event occurred
                after the specified date-time or date-time delta.

-b, --before     (older than) list files for which a specified event occurred
                 before the specified date-time or date-time delta.

A user may specify only the date, only the time, or both the date and time.

```bash

#   YYYY-MM-DDTHH:MM:SS, YYYY-MM-DD, or HH:MM:SS

    lf -a 2026-10-08T22:35:00A
    lf -a 2026-10-08
    lf -a 22:35:00C
    lf -a 2mo
    lf -A 1h30m
    lf -B 2y

```


NOTE: The date and time should be separated by the letter "T". The "-" is used to separate year, month, and day, and the ":" is used to separate hours, minutes, and seconds.

AFTER and BEFORE options may be specified in any order. If both options are specified, lf will list files modified after the AFTER date-time and before the BEFORE date-time.
It is an error to specify a BEFORE date-time that is earlier than the AFTER date-time.

AFTER and BEFORE options may be specified as either short or long options. For example, the following commands are equivalent:

    lf -a 2026-10-08T22:35:00 -b 2026-10-08T22:50:00 /tmp
    lf --after=2026-10-08T22:35:00 --before=2026-10-08T22:50:00 /tmp

To list all files in the /tmp directory that were modified after 1:35 PM on the
current date, use the following command:

    lf -a 13:35:00 /tmp

To list all files in the /tmp directory that were modified after 1:35 PM on
October 8, 2026, use the following command:

    lf -a 2026-10-08T13:35:00 /tmp

To list all files in the /tmp directory that were modified in July, 2026, use
the following command:

    lf /tmp -a 2026-07-01 -b 2026-08-01

# SELECTION CRITERIA

-d, --max_depth=Depth into directory tree

    The default maximum depth is 0, which means no limit. A depth of 1 means only the specified directory, 2 means the specified directory and its immediate subdirectories, and so on.

-H, --include_hidden

    Use -H to include hidden files and directories, which lf excludes
    by default.

-i, --ignore_case

    Use -i to ignore case when searching for files that match the regular
    expression. By default, lf is case-sensitive.

-L, --follow_links

    Use -L to follow links. By default, lf does not follow symbolic
    links.

-p, --include_perms=[sgrwx]

    Use -p to include only files with the specified permissions.

    x-execute

    w-write

    r-read

    s-setuid

    g-setgid

    For example, if you want to include only files that have read and write
    permissions you would use -prw.

    To list all files with the setuid bit, you would use -ps.

-s, --file_size_min=minimum size

      bytes (no suffix)

    K-kilobytes

    M-Megabytes, or

    G-Gigabytes

    Use -s to include only files that are at least the specified size. A
    suffix may be used to specify the size in bytes, kilobytes, megabytes or
    gigabytes. For example, -s10M would include only files that are at least
    10 megabytes in size.

-t, --include_types=pcdbflsu

    p-pipe

    c-character_dev

    d-directory

    b-block_dev

    f-regular_file

    l-link

    s-socket

    u-unknown

    Use -t to include only files of the specified types. To include only
    regular files and directories, you would use -tdf.


-u, --user=User Name of file owner

    Use -u to include only files owned by the specified user. The user name
    should be the login name of the user, not the user ID number.

    To find all the files owned by the user "root", you would use -uroot.

-X, --xdev

    Do not traverse mount points.
    Use -x to exclude files that are on a different file system than the
    specified directory. By default, lf includes files on all file systems.

-L, --follow_links

    Use -L to follow symbolic links. By default, lf does not follow symbolic
    links, except whyile processing command line arguments.

-x, --xtype

    Like -t, --type, except it applies to symbolic links.

    p-pipe

    c-character_dev

    d-directory

    b-block_dev

    f-regular_file

    l-link

    s-socket

    u-unknownk


# REGULAR EXPRESSIONS

Both of the regular expression options, -r and -e may be specified multiple
times on the command line. lf will include files that match any of the regular
expressions specified with the -r option and exclude files that match any of the
regular expressions specified with the -e option.

While multiple regular expressions may be specified as compound expressions, it
may be more intuitive to specify multiple regular expressions with multiple -r or -e options. Either method is valid, and will produce the same results.

-r, --re=Regular expression to search for

    The regular expression should be a properly formatted regular expression
    for which matching files will be listed in the results. By default, lf
    lists all files that match the other criteria specified by the options.
    If you specify a regular expression, only files that match the regular
    expression will be listed.

-e, --ere=Regular expression to exclude from search

    The regular expression should be a properly formatted regular expression
    for which matching files will be excluded from the results.
    
 By default, lf lists all files that match the other criteria specified by the options. If you specify an exclude regular expression, lf omits any files that match the specified regular expression.

# OUTPUT

-S, --sort Sort in Ascending order

    By default, results are not sorted. Use the -S option to sort the results in
    ascending order.

    Example: lf -H -S /tmp

    If the user requires a specialized sort command, ie. specifying a different
    colating sequence or more threads, the output of lf may be piped through
    a custom sort command tailored to the specific needs of the application.

    Example: lf -H | LC_ALL="C" sort --parallel=4 --buffer_size=4G

-R, --sort_reverse Sort in Reverse order

    Use -R to sort the results in reverse order. By default, results
    are not sorted.

# LOGGING

-D, --debug=CIE4YNDAOTSLZX

    The debug option can be used to print various levels of information.
    The levels are as follows:

    C CONFIG        Configuration settings

    I INFO          Informational messages about the program execution

    E ERRORS        Error messages

    4 DEBUG         Debugging

    Y CYCLE         Cyclic links

    N ENQUEUE       Nodes enqueued

    D DEQUEUE       Nodes dequeued

    A ALL           All available information

    O ONLY_ERRORS   Only include error messages. Useful as a diagnostic
                    tool to detect problems in a directory tree.

    T THREADS       Report the number of threads allocated to lf

    S SPIN_COUNT    Report the count of spin loops per operation

    L LOCAL_TIME    Use ISO 8601 local time format for timestamps

    Z ZULU_TIME     Use ISO 8601 UTC time for timestamps

    X CODER_TIME    Use nanoseconds for both elapsed and intervals

    Debug option arguments may be combined in any order. For example, if
    you want to examine a directory tree for bad and problem links, you
    would use -DB or -DBO.


-l, --file_log=IE4YNDATSLZX

    The debug option can be used to log various levels of information.
    The levels are as follows:

    I INFO          Informational messages about the program execution

    E ERRORS        Error messages

    4 DEBUG         Debugging

    Y CYCLE         Cyclic links

    N ENQUEUE       Nodes enqueued

    D DEQUEUE       Nodes dequeued

    A ALL           All available information

    T THREADS       Report the number of threads allocated to lf

    S SPIN_COUNT    Report the count of spin loops per operation

    L LOCAL_TIME    Use ISO 8601 local time format for timestamps

    Z ZULU_TIME     Use ISO 8601 UTC time for timestamps

    X CODER_TIME    Use nanoseconds for both elapsed and intervals

    Debug option arguments may be combined in any order. For example, if
    you want to examine a directory tree for bad and problem links, you
    would use -DB or -DBO.

# OTHER OPTIONS

-?, --help

    Give this help list

--usage

    Give a short usage message

-V, --version

    Print program version

## lfmp lf multi-path

lfmp is a shell script that executes lf on each path specified in a colon separated string of paths. The script will be installed in the same directory as lf.

A helper script, libs, is also provided to print the system library search path,
which it constructs from /etc/ld.so.conf using ldconfig. This script will be installed in the same directory as lf.

* Listing system files:

To list all locations of libcm.so in the system library search path:

```bash
lfmp $(libs) '\/libcm\.so'
/home/bill/menuapp/lib64/libcm.so.0.2.9
/home/bill/menuapp/lib64/libcm.so
/home/bill/menuapp/lib64/libcm.so.0
/lib64/libcm.so.0.2.9
```

* To List all man pages that begin with "view":

    First, check if the MANPATH environment variable is set.

```bash
    echo MANPATH
```

If MANPATH is set, use the following command:

```bash
lfmp "$MANPATH" '\/view.*$'
```

If MANPATH is not set, use the following command:

```bash
lfmp "$(manpath)" '\/view.*$'
```

The output follows:

```bash
/home/bill/menuapp/man/man1/view.1.gz
/usr/share/man/de/man1/view.1.gz
/usr/share/man/da/man1/view.1.gz
/usr/share/man/ru/man1/view.1.gz
/usr/share/man/ja/man1/view.1.gz
/usr/share/man/tr/man1/view.1.gz
/usr/share/man/fr/man1/view.1.gz
/usr/share/man/pl/man1/view.1.gz
/usr/share/man/sv/man1/view.1.gz
/usr/share/man/it/man1/view.1.gz
/usr/share/man/man1/view.1.gz
```

    NOTE: Only the first file listed is C-Menu view's manual page. The remainder are symbolic links to the vim manual page.

    This can be verified with the two following commands:

```bash
lfmp $PATH '\/view$'
/home/bill/menuapp/bin/view
/usr/bin/view
/bin/view
```

```bash
    /bin/view --version | head -1
    VIM - Vi IMproved 9.2 (2026 Feb 14)
```

# OUTPUT

* Errors: lf prints error messages to standard error. If you want to redirect error messages to a file, you can use the following command:

    lf -H 2>error.log

* Standard output: lf prints the list of files that match the specified criteria to standard output. If you want to redirect the output to a file, you can use the following command:

    lf -H >output.log

* Format: lf prints the list of files in a simple format, one file per line. If
  the user provides a full path to the base path directory, lf will print the
full path to each file. If no base path is provided, lf prints files in the
current directory without the leading "./".

* Identifying directories: lf indicates directories by appending "/" to the end
  of the directory name. For example, if the directory "mydir" is found, lf will print "mydir/".


# USAGE TIPS


If specified, DIRECTORY is the top-level directory to search.
REGULAR_EXPRESSION is a properly formatted regular expression for which
matching files will be listed.

lf does not have an "-exec" option like find. Whether you use find, fd, or lf, there is a much better option. That is to pipe the output of find, fd, or lf through xargs. Benchmarks have demonstrated that using xargs with find is significantly faster and easier to use find's -exec option.

Unlike find, but like fd and lf, xargs is a highly optimized, multi-threaded
command to execute commands on files found.

The preferred method for executing commands on files found is to pipe the output lf through xargs. For example, to delete all files found, you can use:

    lf -r '.*\.tmp$' | xargs rm -f

CAUTION: Using xargs with commands that modify or delete files must be done with
great care. Always verify the output of lf before executing any commands that modify or delete files.

xargs is a standard unix command that reads items from standard input and
executes a command with those items as arguments. xargs is a powerful and highly
optimized tool for processing large numbers of files. xargs may also be used
with find and lf. In fact, we found that passing the output of find through xargs
was significantly faster than using the exec option of find.

SUBTLE DIFFERENCES BETWEEN FIND, FD, AND LF: If you are replacing find with lf or
fd in a script, you should be aware that lf and fd omit hidden files and directories by default. You must use the "-H" option with either lf or fd to include hidden files and directories. Also, both lf and fd omit the top-level base path from the output, don't prefix file paths with "./", and indicate directories by appending a "/".

# EXAMPLES

You can use find's -xtype option to identify broken symbolic links as follows:

```bash
find . -xtype l
```

lf can do the same thing, with the following command:

```bash
lf -DBO
```

The "-D" option controls the display of error messages.
The "B" argument to the "-D" option displays error messages when encountering broken symbolic links.
The "O" argument to the "-D" option displays only files with errors,
and because the "B" option is specified, only broken symbolic links will be listed.

The following directory contains badlink1, and badlink2, are symbolic links to non-existent files, and cyclic, which is a symbolic link to to its parent, lftest.

With no options, lf lists all files in the lftest directory, including the
broken and cyclic symbolic links.

```bash
bill@bw1(1)src▶./lf lftest
lftest/badlink1
lftest/badlink2
lftest/cyclic
```

The -DB option does the same thing, but prints error messages about broken
symbolic links to the standard error stream, so it can be captured separately.

```bash
bill@bw1(1)src▶./lf -DB lftest
[2026-12-19T13:01:35-0600][BADLINK ]<lf.c:finder      : 2147> lftest/badlink1,No such file or directory BADLINK: Target does not exist
[2026-12-19T13:01:35-0600][BADLINK ]<lf.c:finder      : 2147> lftest/badlink2,No such file or directory BADLINK: Target does not exist
lftest/badlink1
lftest/badlink2
lftest/cyclic/
```


With the -DBO option, lf only lists the members of lftest that are broken symbolic links. This output is suitable for input to an xarg command or a script.

```bash
bill@bw1(1)src▶./lf -DBO lftest
lftest/badlink1
lftest/badlink2
```

But, with the -DYO option, lf prints only the broken symbolic links.

```bash
bill@bw1(1)src▶./lf -DYO lftest
lftest/cyclic/
```

To list all links in /usr/lib64 that point to nowhere:

```bash
lf -L -DBO /usr/lib64
/usr/lib64/libetestserverutils.so
/usr/lib64/abiword-3.0/liburing-ffi.so
```

Now, here's something you can't do with find or fd. You can search for cyclic symbolic links in a directory tree at nearly full speed.

Well, you can actually do something similar, but it is neither easy, nor fast, nor pretty. These workarounds rely on the stat function call to return an ELOOP error. That works by repeatedly attempting to dereferencing the links until the count of attempts exceeds the maximum number of symbolic links allowed. Perhaps Linus will see fit to remedy that some day.

The following command lists all cyclic symbolic links in the ./lf_test_dir directory tree:

```bash
find -L ./lf_test_dir 2>&1 | grep -E "loop|Too many levels"
find: File system loop detected; the following directory is part of the cycle: ‘./lf_test_dir/link_to_parent’
```

```bash
fd -H -I -L --show-errors '^$' ./lf_test_dir 2>&1 | grep -E "loop|Too many levels"
[fd error]: File system loop found: ./lf_test_dir/link_to_parent points to an ancestor ./lf_test_dir
```

The following command lists all files in the lftest directory, and prints an
error message to standard error about the cyclic link. The other two files in
the directory are broken symbolic links, and are listed without error messages.

```bash
bill@bw1(0)src▶./lf -DY lftest
[2026-12-19T22:38:43-0600][CYCLE   ]<lf.c:finder      : 2209> Target item: dev: 66309, ino: 5122521, Name: lftest/cyclic
lftest/badlink1
lftest/badlink2
```

Or, you can use the following command direct errors to lftest.err

```bash
bill@bw1(0)src▶./lf -DY lftest 2>lftest.err
lftest/badlink1
lftest/badlink2
lftest/cyclic/

cat lftest.err
[2026-12-19T23:11:57-0600][CYCLE]<lf.c:finder      : 2204> Target item: dev: 66309, ino: 5122521, Name: lftest/cyclic
```

If you want to list only the cyclic symbolic links that you can use as input for xargs or a script, you can use the following command:

```bash
bill@bw1(0)src▶./lf -DYO lftest
lftest/cyclic/
```

If you want to list both badlinks and cyclic links, with errors directed to
lftest.err, use the following command:

```bash
bill@bw1(0)src▶./lf -DYO lftest 2>lftest.err
lftest/badlink1
lftest/badlink2
lftest/cyclic/

cat lftest.err
[2026-12-19T23:11:57-0600][BADLINK]<lf.c:finder      : 2147> lftest/badlink1,No such file or directory BADLINK: Target does not exist
[2026-12-19T23:11:57-0600][BADLINK]<lf.c:finder      : 2147> lftest/badlink2,No such file or directory BADLINK: Target does not exist
[2026-12-19T23:11:57-0600][CYCLE]<lf.c:finder      : 2204> Target item: dev: 66309, ino: 5122521, Name: lftest/cyclic
```

More on Date Ranges

First, list the bill_ui_*.log files in the /tmp directory using ls:

    ls -l /tmp/bill_ui_*.log
    -rw-r--r-- 1 bill bill 1758 Oct  8 22:34 /tmp/bill_ui_20261008223442.log
    -rw-r--r-- 1 bill bill 1758 Oct  8 22:43 /tmp/bill_ui_20261008224347.log
    -rw-r--r-- 1 bill bill 1240 Oct  8 22:44 /tmp/bill_ui_20261008224350.log
    -rw-r--r-- 1 bill bill 1242 Oct  8 22:48 /tmp/bill_ui_20261008224854.log
    -rw-r--r-- 1 bill bill 1242 Oct  8 22:51 /tmp/bill_ui_20261008225104.log


That was ls, not lf. We did that so you could reference the date-times. Now list all files in the /tmp directory that have a modification time between 22:35 and 22:50 on October 8, 2026 using lf:

    lf /tmp -a 2026-10-08T22:35:00 -b 2026-10-08T22:50:00 | sort
    /tmp/bill_ui_20261008224347.log
    /tmp/bill_ui_20261008224350.log
    /tmp/bill_ui_20261008224854.log

This handy capability is especially useful for freeing up disk space by deleting
temporary files, log files, and installation artifacts that are no longer
needed.

    lf /var/log -b 2026-07-31T00:00:00 | xargs rm -f

    NOTE: It is highly recommended that you have "safe rm" installed on your
    system. Safe rm copies files to your trash directory before deleting them.
    Once you are comfortable that the files are no longer needed, you can empty
    your trash directory. See C-Menu Augmentation.

List all files in the current directory and its subdirectories that have a .txt extension:

    lf -r '.*\.txt$'

List all files in the current directory and its subdirectories that have a .txt
or a .md extension.

    lf -r '.*\.(txt|md)$'

    lf -r '\.txt$' -r '\.md$'

List all C source files in the /usr/src directory that were modified after January 1, 2025:

    lf -r '.*\.[ch]$' -a 2025-01-01T00:00:00 /usr/src

List all files in the /var/log directory that are larger than 100 megabytes:

    lf -s 100M /var/log

List all files in the /home directory that were modified after January 1, 2025:

    lf -a 2025-01-01T00:00:00 /home

List all files in the /usr directory that are owned by the user "bill":

    lf -u bill /usr

List all files in the /tmp directory that are symbolic links:

    lf -t l /tmp

List all files in the /var directory that have read and write permissions for the owner:

    lf -p rw /var

List all files in the /home directory that have a .log extension and were modified before June 1, 2025:

    lf -r '.*\.log$' -b 2025-06-01T00:00:00 /home

Count the number of files in a directory tree using only 2 threads:

    lf -L -H -T2 /path/to/directory | wc -l

    If you don't specify the number of threads, lf will use a reasonable value.

Compare number of files found in the current working directory by find, fd, and lf:

    find . | wc -l
    581

    fd . -H -I | wc -l
    580

    lf -H | wc -l
    580

    Note: Subtract 1 from the count reported by find as it includes the top-level
    base path. fd and lf exclude the top-level base path as it would be tautological.


# TROUBLESHOOTING

The following error description provided by the operating system may be misleading.

```bash
lf /bin
OPEN_FAIL,/bin,40:Too many levels of symbolic links
```

A better description might be:

```bash
/bin is a symbolic link. Use the lf -L option to follow links.
```

# REPORTING BUGS

Report bugs to <billxwaller@gmail.com>.

# COPYRIGHT

Copyright © 2026 Bill Waller.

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

C-Menu Menu, Form, Pick, View, RSH, C-Keys

```
lf - A lightning fast, lock-free, multi-threaded file finder for linux
Copyright © Bill Waller 2025, 2026
MIT License
billxwaller@gmail.com
7t5v3xbwlf
```
