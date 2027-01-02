/*  lf.c
    lf - A lightning fast, lock-free, multi-threaded file finder for linux
    Copyright © Bill Waller 2025, 2026
    MIT License
    billxwaller@gmail.com
    7t5v3xbwlf
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#ifndef _XOPEN_SOURCE
#define _XOPEN_SOURCE 700
#endif
#include "lf.h"
#include <argp.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <grp.h>
#include <inttypes.h>
#include <linux/futex.h>
#include <linux/limits.h>
#include <locale.h>
#include <pthread.h>
#include <pwd.h>
#include <regex.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <sys/sysmacros.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#ifdef F_VALGRIND
#include <valgrind/helgrind.h>
#endif
MemMetrics mm;
char em0[MAXLEN];
char em1[MAXLEN];
char em2[MAXLEN];
char em3[MAXLEN];
char em4[MAXLEN];
#undef DEBUG_TIME
struct tm tm_info;

// char *xpath;
const char *argp_program_version = LF_VERSION;
const char *argp_program_bug_address = "billxwaller@gmail.com";
const char doc[] =
    GREEN("If specified, DIRECTORY is the top-level directory to search. If not specified, the current directory is used. As of version 0.4.0, regular expressions must be specified as options.");
bool is_hidden(const char *);
bool is_dirsys(const char *);
static char args_doc[] = RED("[\033[31mDIRECTORY\033[0m]");
TerminationStatus termination_status;
const char *log_s[] = {LOG_LEVEL_LIST(AS_STRINGS)};
int stdin_fd, stdout_fd, stderr_fd, tty_fd, pipe_in, pipe_out;
/**
 * @brief Log level structure.
 *
 * This structure defines the properties of a log level, including its
 * character representation, name, bitmask, and ANSI color code for terminal
 * output.
 */
// C-CONFIG, I- INFO, E-ERROR, 4-DEBUG, Y-CYCLE, B-BADLINK, N-ENQUEUE,
// D-DEQUEUE, A-ALL, O-ONLY_ERRORS, T-THREADS, S-SPIN_COUNT, L-LOCAL_TIME,
// Z-ZULU_TIME, X-CODER_TIME"
LogLevelMeta log_level_meta[] = {
    [LL_NONE] = {'0', "NONE", 0, "\033[37m"},
    [LL_CONFIG] = {'C', "CONFIG", 1, "\033[37m"},
    [LL_INFO] = {'I', "INFO", (1 << 2), "\033[1;30;46m"},
    [LL_ERROR] = {'E', "ERROR", (1 << 3), "\033[1;38;2;255;150;0m"},
    [LL_DEBUG] = {'4', "DEBUG", (1 << 4), "\033[31m"},
    [LL_CYCLE] = {'Y', "CYCLE", (1 << 5), "\033[33m"},
    [LL_BADLINK] = {'B', "BADLINK", (1 << 6), "\033[35m"},
    [LL_ENQUEUE] = {'N', "ENQUEUE", (1 << 7), "\033[35m"},
    [LL_DEQUEUE] = {'D', "DEQUEUE", (1 << 8), "\033[36m"},
    [LL_ALL] = {'A', "ALL", 0b011111111, "\033[1;47;30m"},
    [LL_ONLY_ERRORS] = {'O', "ONLY_ERRORS", (1 << 9), "\033[1;47;30m"},
    [LL_THREADS] = {'T', "THREADS", (1 << 10), "\033[1;47;30m"},
    [LL_SPIN_COUNT] = {'S', "SPIN_COUNT", (1 << 11), ""},
    [LL_STAGING] = {'G', "STAGING", (1 << 12), ""},
    [LL_UNMASKABLE] = {'U', "UNMASKABLE", 0b0111111111111, "\033[1;40;35m"},
    {'R', "RESET", 0, "\033[0m"},
};
const char *tss_s[] = {TIMESTAMP_STYLE(AS_STRINGS)};
const char *sgr_s[] = {ANSI_COLOR_LIST(AS_STRINGS)};
/**
 * @brief ANSI color codes for terminal output.
 *
 * This array defines the ANSI color codes for various colors used in terminal
 * output. Each index corresponds to a specific color, and the value at that
 * index is the ANSI escape code for that color.
 */
const char *sgr_c[] = {
    [AC_BLACK] = "\033[30m",
    [AC_RED] = "\033[31m",
    [AC_GREEN] = "\033[32m",
    [AC_YELLOW] = "\033[33m",
    [AC_BLUE] = "\033[34m",
    [AC_CYAN] = "\033[35m",
    [AC_MAGENTA] = "\033[36m",
    [AC_WHITE] = "\033[37m",
    [AC_BBLACK] = "\033[1;30m",
    [AC_BRED] = "\033[1;31m",
    [AC_BGREEN] = "\033[1;32m",
    [AC_BYELLOW] = "\033[1;33m",
    [AC_BBLUE] = "\033[1;34m",
    [AC_BCYAN] = "\033[1;35m",
    [AC_BMAGENTA] = "\033[1;36m",
    [AC_BWHITE] = "\033[1;37m",
    [AC_ORANGE] = "\033[38;5;214m",
    [AC_BORANGE] = "\033[1;38;2;255;150;0m",
    [AC_RESET] = "\033[0m",
};
int lfargc;
char *lfargs[3];
char *exec;
char *file_types_p;
char *perms_p;
char *debug_p;
char *log_p;
static inline uint32_t node_alloc(GlobalContext *__G);
static inline void node_free(GlobalContext *__G, uint32_t idx);
/**
 * @brief Waits for the work epoch to change.
 *
 * This function uses a futex to wait for the work epoch to change. It blocks
 * the calling thread until the work epoch is updated by another thread, or
 * until a timeout occurs. The expected_epoch parameter is used to specify the
 * value of the work epoch that the calling thread expects. If the work epoch
 * does not match this value, the thread will be woken up.
 *
 * @param __G Pointer to the GlobalContext structure containing configuration
 *            and state information.
 * @param expected_epoch The expected value of the work epoch that the calling
 *                       thread is waiting for.
 */
static inline void futex_wait_epoch(GlobalContext *__G, uint32_t expected_epoch) {
    syscall(SYS_futex, &__G->work_epoch, FUTEX_WAIT_PRIVATE, expected_epoch, NULL, NULL, 0);
}
/**
 * @brief Wakes up worker threads waiting on the work epoch.
 *
 * This function increments the work epoch and wakes up a specified number of
 * worker threads that are waiting for work. It uses a futex to efficiently
 * wake up the threads.
 *
 * @param __G Pointer to the GlobalContext structure containing configuration
 *            and state information.
 * @param count The number of worker threads to wake up.
 */
static inline void futex_wake_workers(GlobalContext *__G, int count) {
    atomic_fetch_add_explicit(&__G->work_epoch, 1, memory_order_release);
    uint32_t waiting_workers = atomic_load_explicit(&__G->waiting_workers, memory_order_acquire);
    if (waiting_workers > 0)
        syscall(SYS_futex, &__G->work_epoch, FUTEX_WAKE_PRIVATE, count, NULL, NULL, 0);
}
/**
 * @brief A mask array for file types.
 *
 * This array is used to map file type indices to their corresponding bitmask
 * values. Each index corresponds to a specific file type, and the value at
 * that index represents the bitmask for that file type.
 *
 * Index mapping:
 * 0: No type
 * 1: FIFO (named pipe)
 * 2: Character device
 * 3: Directory
 * 4: Block device
 * 5: Regular file
 * 6: Symbolic link
 * 7: Socket
 * 8-14: Reserved for future use or unknown types
 */
unsigned char const lf_type_mask[15] = {
    0, 0b00000001, 0b00000010, 0, 0b00000100, 0, 0b00001000, 0,
    0b00010000, 0, 0b00100000, 0, 0b01000000, 0, 0b10000000};

static struct argp_option options[] = {

    // General Options
    {_(""), 0, 0, OPTION_DOC | OPTION_NO_USAGE, _(""), 00},
    {"", 0, 0, OPTION_DOC | OPTION_NO_USAGE, ORANGE("GENERAL"), 01},
    {"use_colors", 'C', "ANT", OPTION_ARG_OPTIONAL, GREEN("Use colors A=always, N=Never, T=Terminal"), 02},
    {"count", 'c', 0, 0, GREEN("Count files"), 03},
    {"fast_output", 'F', "ANT", OPTION_ARG_OPTIONAL,
     GREEN("Fast output, A-Always may overrun slow receiver, N-Never"), 04},
    {"nthreads", 'T', "threads", 0, GREEN("Number of threads"), 05},

    // 1-Date Range
    {_(""), 0, 0, OPTION_DOC | OPTION_NO_USAGE, _(""), 10},
    {"", 0, 0, OPTION_DOC | OPTION_NO_USAGE, ORANGE("DATE RANGE"), 11},

    {"after", 'a', _("time"), 0,
     GREEN("After (newer than) YYYY-MM-DDTHH:MM:SS or Nx, where N is a number and x is y-years, mo-months, d-days, h-hours, m-minutes, s-seconds, Suffix: A-access, B-birth, C-change, M-modification"), 12},

    {"before", 'b', _("time"), 0,
     GREEN("Before (older than) YYYY-MM-DDTHH:MM:SS or Nx, where N is the number and x is y-years, mo-months, d-days, h-hours, m-minutes, s-seconds, Suffix: A-access B-birth, C-change, M-modification"), 13},

    // 2-Selection criteria
    {_(""), 0, 0, OPTION_DOC | OPTION_NO_USAGE, _(""), 20},
    {"", 0, 0, OPTION_DOC | OPTION_NO_USAGE, ORANGE("SELECTION CRITERIA"), 21},
    {"max_depth", 'd', _("number"), 0, GREEN("Depth into directory tree"), 22},
    {"include_hidden", 'H', "o", OPTION_ARG_OPTIONAL,
     GREEN("Include hidden files, d=suppress hidden directories, o=hidden only"), 23},
    {"ignore_case", 'i', 0, 0, GREEN("Search ignore case"), 24},

    {"inode", 'I', "ino_t", 0, GREEN("Find inode number"), 25},

    {"follow_links", 'L', 0, 0, GREEN("Follow symbolic links"), 27},
    {"include_perms", 'p', _("sgrwx"), 0,
     GREEN("x-execute, w-write, r-read, s-setuid, g-setgid"), 28},
    {"file_size_min", 's', _("size"), 0,
     GREEN("No Suffix-bytes, K-kilobytes, M-Megabytes, or G-Gigabytes"), 29},
    {"include_types", 't', _("pcdbflsu"), 0,
     GREEN("p-pipe, c-character_dev, d-directory, b-block_dev, f-regular_file, "
           "l-link, s-socket, u-unknown"),
     30},
    {"include_xtypes", 'x', _("pcdbflsu"), 0, GREEN("p-pipe, c-character_dev, d-directory, b-block_dev, f-regular_file, "
                                                    "l-link, s-socket, u-unknown"),
     31},
    {"user", 'u', _("user name"), 0, GREEN("User Name of file owner "), 29},
    {"xdev", 'X', _("bool"), 0, GREEN("Do not traverse mount points"),
     32},

    // 4-regular expressions
    {_(""), 0, 0, OPTION_DOC | OPTION_NO_USAGE, _(""), 40},
    {"", 0, 0, OPTION_DOC | OPTION_NO_USAGE, ORANGE("REGULAR EXPRESSIONS"), 41},
    {"re", 'r', _("regex"), 0, GREEN("Regular expression to search for"), 42},
    {"ere", 'e', _("regex"), 0, GREEN("Regular expression to exclude"), 43},

    // 6-Output
    {_(""), 0, 0, OPTION_DOC | OPTION_NO_USAGE, _(""), 60},
    {"", 0, 0, OPTION_DOC | OPTION_NO_USAGE, ORANGE("OUTPUT"), 61},
    {"sort", 'S', 0, 0, GREEN("Sort in Ascending order"), 62},
    {"sort_reverse", 'R', 0, 0, GREEN("Sort in Reverse order"), 63},
    {"null", 'n', 0, 0, GREEN("null line termination (for xargs --null)"), 64},

    // 8-Logging
    {_(""), 0, 0, OPTION_DOC | OPTION_NO_USAGE, _(""), 80},
    {"", 0, 0, OPTION_DOC | OPTION_NO_USAGE, ORANGE("LOGGING"), 81},
    {"disp_log", 'D', "CIE4YNDAOTSLZX", 0,
     GREEN("C-CONFIG, I-INFO, E-ERROR, 4-DEBUG, Y-CYCLE, B-BADLINK, N-ENQUEUE, D-DEQUEUE, A-ALL, O-ONLY_ERRORS, T-THREADS, S-SPIN_COUNT, L-LOCAL_TIME, Z-ZULU_TIME, X-CODER_TIME"),
     83},
    {"file_log", 'l', "IE4YNDATSLZX", 0, GREEN("C-CONFIG, I-INFO, E-ERROR, 4-DEBUG, Y-CYCLE, B-BADLINK, N-ENQUEUE, D-DEQUEUE, A-ALL, L-LOCAL_TIME, Z-ZULU_TIME, X-CODER_TIME"),
     84},
    {_(""), 0, 0, OPTION_DOC | OPTION_NO_USAGE, _(""), 90},
    {"", 0, 0, OPTION_DOC | OPTION_NO_USAGE, ORANGE("OTHER"), 91},
    {"inode_unlink", 'U', "ino_t", 0, GREEN("Unlink (delete) file or directory with inode number"), 92},

    {0},
};

/**
 * @brief Parses command-line options and arguments.
 *
 * This function is called by the argp library to handle each command-line
 * option and argument. It updates the GlobalContext structure based on the
 * provided options and arguments.
 *
 * @param key The option key (character) being processed.
 * @param arg The argument associated with the option, if any.
 * @param state The current state of the argument parser.
 *
 * @return Returns 0 on success, or ARGP_ERR_UNKNOWN if the option is unknown.
 */
static error_t parse_opt(int key, char *arg, struct argp_state *state) {
    GlobalContext *__G = state->input;
    int i = 0;
    bool a_toi_error = false;
    switch (key) {
    case 'a':
        if (arg[0] == '-') {
            // cull the leading '-' from the argument string
            char *d = arg;
            char *s = arg;
            while (*++s)
                *d++ = *s;
            *d = '\0';
        }
        __G->after_event = get_file_event(arg);
        if (string_contains(arg, "-T:"))
            __G->after = parse_local_date_time(arg);
        else
            __G->after = parse_date_time_delta(arg);
        if (__G->before != 0) {
            if (__G->after && __G->before && __G->before < __G->after) {
                fprintf(stderr, _("-a time must be before -b time.\n"));
                __G->after = 0;
            }
        }
        break;
    case 'b':
        if (arg[0] == '-') {
            // cull the leading '-' from the argument string
            char *d = arg;
            char *s = arg;
            while (*++s)
                *d++ = *s;
            *d = '\0';
        }
        __G->before_event = get_file_event(arg);
        if (string_contains(arg, "-T:"))
            __G->before = parse_local_date_time(arg);
        else
            __G->before = parse_date_time_delta(arg);
        if (__G->after != 0) {
            if (__G->after && __G->before && __G->before < __G->after) {
                fprintf(stderr, _("-b time must be after -a time.\n"));
                __G->before = 0;
            }
        }
        break;
    case 'c':
        __G->count = true;
        if (arg && arg[0] != '\0') {
            if (strcmp(arg, "s") == 0)
                __G->count_silently |= true;
        }
        break;
    case 'C':
        __G->when_colors = 'A';
        if (arg && arg[0] != '\0') {
            switch (arg[0]) {
            case 'A': // ALWAYS
                __G->when_colors = 'A';
                break;
            case 'N': // NEVER
                __G->when_colors = 'N';
                break;
            case 'T': // TERMINAL DETECTION
                __G->when_colors = 'T';
                break;
            default:
                break;
            }
        }
        break;
    case 'd':
        if (arg && arg[0] != '\0')
            __G->max_depth = a_toi(arg, &a_toi_error);
        break;
    case 'e':
        __G->ere[__G->ere_idx++] = strdup(arg);
        __G->flags |= LF_EXC_REGEX;
        break;
    case 'F':
        __G->when_fast_output = 'A';
        if (arg && arg[0] != '\0') {
            switch (arg[0]) {
            case 'A': // ALWAYS
                __G->when_fast_output = 'A';
                break;
            case 'N': // NEVER
                __G->when_fast_output = 'N';
                break;
            case 'T': // TYPE DETECTION
                __G->when_fast_output = 'T';
                break;
            default:
                break;
            }
        }
        break;
    case 'H':
        __G->include_hidden = true; // Include hidden files
        __G->hidden_only = false;
        __G->flags &= ~(LF_HIDE); // Turn hide flag off
        if (arg && arg[0] != '\0') {
            switch (arg[0]) {
            case 'o': // INCLUDE ONLY HIDDEN
                __G->include_hidden = true;
                __G->hidden_only = true;
                break;
            default:
                break;
            }
        }
        break;
    case 'i':
        __G->ignore_case = true;
        break;
    case 'I':
        if (arg) {
            if (arg[0] != '\0')
                sscanf(&arg[1], "%zu", &__G->ino);
            if (__G->ino == 0) {
                fprintf(stderr, _("Invalid inode number: %s\n"), arg);
                exit(EXIT_FAILURE);
            }
            __G->f_ino = false;
        }
        break;
    case 'U':
        if (arg) {
            if (arg[0] != '\0')
                sscanf(arg, "%zu", &__G->delete_ino);
            if (__G->delete_ino == 0) {
                fprintf(stderr, _("Invalid inode number: %s\n"), arg);
                exit(EXIT_FAILURE);
            }
            __G->ino = __G->delete_ino;
            __G->f_ino = true;
        }
        break;
    case 'D':
        // C-CONFIG, I- INFO, E-ERROR, 4-DEBUG, Y-CYCLE, N-ENQUEUE, D-DEQUEUE,
        // A-ALL, O-ONLY_ERRORS, T-THREADS, S-SPIN_COUNT
        // L-LOCAL_TIME, Z-ZULU_TIME, X-CODER_TIME
        // CIE4YNDAOTSLZX
        if (arg && arg[0] != '\0') {
            log_p = strdup(arg);
            while (log_p[i]) {
                switch (log_p[i]) {
                case 'C': // CONFIG
                    __G->disp_level_mask |= log_level_meta[LL_CONFIG].bits;
                    break;
                case 'I': // INFO:
                    __G->disp_level_mask |= log_level_meta[LL_INFO].bits;
                    break;
                case 'E': // ERROR
                    __G->disp_level_mask |= log_level_meta[LL_ERROR].bits;
                    break;
                case '4': // DEBUG
                    __G->disp_level_mask |= log_level_meta[LL_DEBUG].bits;
                    break;
                case 'Y': // CYCLE
                    __G->disp_level_mask |= log_level_meta[LL_CYCLE].bits;
                    break;
                case 'B': // BADLINK
                    __G->disp_level_mask |= log_level_meta[LL_BADLINK].bits;
                    break;
                case 'N': // ENQUEUE
                    __G->disp_level_mask |= log_level_meta[LL_ENQUEUE].bits;
                    break;
                case 'D': // DEQUEUE
                    __G->disp_level_mask |= log_level_meta[LL_DEQUEUE].bits;
                    break;
                case 'A': // ALL
                    __G->disp_level_mask |= log_level_meta[LL_ALL].bits;
                    break;
                case '0':
                case 'O': // ONLY_ERRORS
                    __G->only_errors = true;
                    __G->disp_level_mask |= log_level_meta[LL_ONLY_ERRORS].bits;
                    break;
                case 'T': // THREAD_COUNT
                    __G->f_report_nthreads = true;
                    break;
                case 'L': // LOCAL
                    __G->disp_timestamp_style = TS_LOCAL_TIME;
                    break;
                case 'Z': // ZULU
                    __G->disp_timestamp_style = TS_ZULU_TIME;
                    break;
                case 'X': // CODER
                    __G->disp_timestamp_style = TS_CODER_TIME;
                    break;
                default:
                    break;
                }
                i++;
            }
            free(log_p);
        }
        break;
    case 'l':
        //           I- INFO, E-ERROR, 4-DEBUG, Y-CYCLE, N-ENQUEUE, D-DEQUEUE,
        // A-ALL,                T-THREADS, S-SPIN_COUNT
        // L-LOCAL_TIME, Z-ZULU_TIME, X-CODER_TIME
        // .IE4YNDA.TSLZX
        if (arg && arg[0] != '\0') {
            log_p = strdup(arg);
            while (log_p[i]) {
                switch (log_p[i]) {
                case 'I': // INFO:
                    __G->file_level_mask |= log_level_meta[LL_INFO].bits;
                    break;
                case 'E': // ERROR
                    __G->file_level_mask |= log_level_meta[LL_ERROR].bits;
                    break;
                case '4': // DEBUG
                    __G->file_level_mask |= log_level_meta[LL_DEBUG].bits;
                    break;
                case 'Y': // CYCLE
                    __G->file_level_mask |= log_level_meta[LL_CYCLE].bits;
                    break;
                case 'B': // BADLINK
                    __G->file_level_mask |= log_level_meta[LL_BADLINK].bits;
                    break;
                case 'N': // ENQUEUE
                    __G->file_level_mask |= log_level_meta[LL_ENQUEUE].bits;
                    break;
                case 'D': // DEQUEUE
                    __G->file_level_mask |= log_level_meta[LL_DEQUEUE].bits;
                    break;
                case 'A': // ALL
                    __G->file_level_mask |= log_level_meta[LL_ALL].bits;
                    break;
                case 'T': // THREADS
                    __G->f_report_nthreads = true;
                    break;
                case 'L': // LOCAL
                    __G->file_timestamp_style = TS_LOCAL_TIME;
                    break;
                case 'Z': // ZULU
                    __G->file_timestamp_style = TS_ZULU_TIME;
                    break;
                case 'X': // CODER
                    __G->file_timestamp_style = TS_CODER_TIME;
                    break;
                default:
                    break;
                }
                i++;
            }
            free(log_p);
        }
        break;
    case 'L':
        __G->follow_links = true; // follow symbolic links
        break;
    case 'n':
        __G->line_terminator = '\0';
        break;
    case 'p':
        perms_p = arg;
        while (perms_p[i]) {
            switch (perms_p[i++]) {
            case 'g':
                __G->include_perms |= LF_ISGID;
                break;
            case 'r':
                __G->include_perms |= LF_IRUSR;
                break;
            case 's':
                __G->include_perms |= LF_ISUID;
                break;
            case 'w':
                __G->include_perms |= LF_IWUSR;
                break;
            case 'x':
                __G->include_perms |= LF_IXUSR;
                break;
            default:
                break;
            }
        }
        break;
    case 'R':
        __G->sort_reverse = true;
        break;
    case 'r':
        __G->re[__G->re_idx++] = strdup(arg);
        __G->flags |= LF_REGEX;
        break;
    case 'S':
        __G->sort = true;
        break;
    case 'W':
        __G->depth_first = true;
        break;
    case 's':
        __G->file_size_min = (intmax_t)(a_to_ul(arg));
        break;
    case 'T':
        if (arg && arg[0] != '\0')
            __G->nthreads = a_toi(arg, &a_toi_error);
        break;
    case 't':
        file_types_p = arg;
        while (file_types_p[i]) {
            switch (file_types_p[i++]) {
            case 'b':
                __G->include_types |= LF_BLK;
                break;
            case 'c':
                __G->include_types |= LF_CHR;
                break;
            case 'd':
                __G->include_types |= LF_DIR;
                break;
            case 'p':
                __G->include_types |= LF_FIFO;
                break;
            case 'l':
                __G->include_types |= LF_LNK;
                break;
            case 'f': // for regular files, 'f' is more intuitive than 'r'
            case 'r': // regular files are the most common type, so 'r' is also
                      // accepted
                __G->include_types |= LF_REG;
                break;
            case 's':
                __G->include_types |= LF_SOCK;
                break;
            case 'u':
                __G->include_types |= LF_NONE;
                break;
            default:
                break;
            }
        }
        break;
    case 'x':
        file_types_p = arg;
        while (file_types_p[i]) {
            switch (file_types_p[i++]) {
            case 'b':
                __G->include_xtypes |= LF_BLK;
                break;
            case 'c':
                __G->include_xtypes |= LF_CHR;
                break;
            case 'd':
                __G->include_xtypes |= LF_DIR;
                break;
            case 'p':
                __G->include_xtypes |= LF_FIFO;
                break;
            case 'l':
                __G->include_xtypes |= LF_LNK;
                break;
            case 'f': // for regular files, 'f' is more intuitive than 'r'
            case 'r': // regular files are the most common type, so 'r' is also
                      // accepted
                __G->include_xtypes |= LF_REG;
                break;
            case 's':
                __G->include_xtypes |= LF_SOCK;
                break;
            case 'u':
                __G->include_xtypes |= LF_NONE;
                break;
            default:
                break;
            }
        }
        break;
    case 'u':
        __G->user_name = strdup(arg);
        struct passwd *pwd = getpwnam(arg);
        if (pwd) {
            __G->user_id = (uintmax_t)pwd->pw_uid;
            __G->flags |= LF_USER;
        } else
            fprintf(stderr, _("User '%s' not found.\n"), arg);
        break;
    case 'X':
        __G->xdev = true;
        break;
    case ARGP_KEY_ARG:
        if (state->arg_num == 0 || state->arg_num == 1) {
            lfargs[state->arg_num] = arg;
            lfargc = state->arg_num + 1;
        } else {
            argp_usage(state);
        }
        break;
    case ARGP_KEY_END:
        break;
    default:
        return ARGP_ERR_UNKNOWN;
    }
    return 0;
}
/**
 * @brief The argp structure for command-line argument parsing.
 *
 * This structure defines the options, parsing function, argument documentation,
 * and program documentation for the command-line interface of the program.
 */
static struct argp argp = {options, parse_opt, args_doc, doc,
                           nullptr, nullptr, nullptr};

int main(int argc, char **argv) {
    setlocale(LC_NUMERIC, "");
    int stack_base;
    mm.stack_base = (uintptr_t)&stack_base;
    // GlobalContext __g;
    // GlobalContext *__G = &__g;
    GlobalContext *__G = (GlobalContext *)calloc(1, sizeof(GlobalContext));
    __G->count = 0;
    termination_status = TS_ERROR;
    __G->error_count = 0;
    __G->disp_level_mask = 0;
    __G->file_level_mask = 0;
    __G->f_logging = false;
    __G->log_fd = -1;
    __G->base_path[0] = '\0';
    __G->rmet_fd = -1;
    __G->rmet_file_spec = "/tmp/lf_rmet.log";
    __G->log_error_count = false;
    __G->nthreads = 0;
    __G->ignore_case = false;
    __G->include_types = 0;
    __G->include_xtypes = 0;
    __G->sort = false;
    __G->sort_reverse = false;
    __G->file_timestamp_style = TS_LOCAL_TIME;
    __G->disp_timestamp_style = TS_LOCAL_TIME;
    __G->include_hidden = false; // By default, hidden files are suppressed.
    __G->hidden_only = false;
    __G->flags |= LF_HIDE; // Turn hide flag on
    __G->depth_first = false;
    __G->follow_links = false;
    __G->count = false;
    __G->count_silently = false;
    __G->sbuffer = "1G";
    __G->xdev = false;
    __G->re_idx = 0;
    __G->re[0] = NULL;
    __G->ere_idx = 0;
    __G->ere[0] = NULL;
    __G->when_colors = 'T'; // Terminal detection
    __G->f_colors = false;
    __G->only_errors = false;
    __G->ignore_case = false;
    __G->f_report_nthreads = false;
    __G->when_fast_output = 'A'; // Type detection
    __G->fast_output = true;
    __G->line_terminator = '\n';
    // setvbuf(stdout, NULL, _IOLBF, 0);
    fcntl(STDOUT_FILENO, F_SETPIPE_SZ, 1048576); // 1 MB (up to /proc/sys/fs/pipe-max-size)

#ifdef DEBUG_STRUCT
    rmet_log("__G",
             &__g,
             sizeof(GlobalContext));
#endif
    char tmp_str[MAX_PATH_LEN];
    int err = argp_parse(&argp, argc, argv, 0, 0, __G);
    if (err != 0) {
        fprintf(stderr, "%s: %s\n", argv[0], strerror(err));
        return EXIT_FAILURE;
    }
    if (lfargc > 0) {
        if (__G->base_path[0] == '\0') {
            strnz__cpy(tmp_str, lfargs[0], MAXLEN - 1);
            expand_tilde(tmp_str, MAXLEN - 1);
            if (is_directory(tmp_str) || is_symlink_to_dir(tmp_str))
                strnz__cpy(__G->base_path, tmp_str, MAXLEN - 1);
        } else {
            fprintf(stderr,
                    _("lf: '%s' is not a directory\n"), lfargs[0]);
            exit(EXIT_FAILURE);
        }
    } else
        strnz__cpy(__G->base_path, ".", MAXLEN - 1);

    int nprocs = get_nprocs();
    // Normalize __G->nthreads
    if (__G->nthreads >= nprocs)
        __G->nthreads = nprocs;
    else {
        if (__G->nthreads <= -nprocs)
            __G->nthreads = 1;
        else if (__G->nthreads < 0)
            __G->nthreads += nprocs;
    }
    if (__G->nthreads == 0) {
        // If the user has not specified the number of threads,
        // we will use 80% of the available processors.
        double nthreads = (double)nprocs;
        if (__G->sort)
            nthreads -= (nthreads * .40) - .99;
        else
            nthreads -= (nthreads * .25) - .99;
        __G->nthreads = (int)nthreads;
        __G->rthreads = nprocs - (int)nthreads;
    }
    if (__G->f_report_nthreads)
        fprintf(stderr, "Using %d of %d threads\n",
                __G->nthreads, __G->nthreads + __G->rthreads);
    if (__G->when_colors == 'A')
        __G->f_colors = true;
    else if (__G->when_colors == 'N')
        __G->f_colors = false;
    else
        __G->f_colors = isatty(STDOUT_FILENO);
    if (__G->f_colors == true) {
        parse_ls_colors(&__G->dc);
        __G->dir_code = __G->dc.di;
        __G->dir_code_len = strlen(__G->dc.di);
    }
    __G->fast_output = true;
    if (__G->when_fast_output == 'A')
        __G->fast_output = true;
    else if (__G->when_fast_output == 'N')
        __G->fast_output = false;
    else {
        __G->output_type = OT_NOT_DETERMINED;
        if (isatty(STDOUT_FILENO))
            __G->output_type = OT_TERMINAL;
        else {
            struct statx stx = {0};
            if (statx(STDOUT_FILENO, NULL, AT_STATX_DONT_SYNC, STATX_MODE, &stx) == 0) {
                if (S_ISREG(stx.stx_mode)) {
                    __G->output_type = OT_REG;
                } else if (S_ISFIFO(stx.stx_mode)) {
                    __G->output_type = OT_PIPE;
                } else if (S_ISSOCK(stx.stx_mode)) {
                    __G->output_type = OT_SOCK;
                }
            } else {
                struct stat sb;
                if (fstat(STDOUT_FILENO, &sb) == -1) {
                    fprintf(stderr, "fstat failed on STDOUT\n");
                    return 1;
                }
                if (S_ISREG(sb.st_mode)) {
                    __G->output_type = OT_REG;
                } else if (S_ISFIFO(sb.st_mode)) {
                    __G->output_type = OT_PIPE;
                } else if (S_ISSOCK(sb.st_mode)) {
                    __G->output_type = OT_SOCK;
                }
            }
            if (__G->output_type == OT_TERMINAL || __G->output_type == OT_REG)
                __G->fast_output = true;
            else
                __G->fast_output = false;
        }
    }
    termination_status = TS_SUCCESS;
    if (!__G->sort) {
        run_lf(__G, argc, argv);
    } else
        termination_status = sort_lf_output(__G, argc, argv);
    if (__G->count) {
        size_t count = atomic_load(&__G->file_count);
        fprintf(stderr, _("Files: %zu\n"), count);
    }
    atomic_load(&__G->error_count);
    if (__G->log_error_count && __G->error_count > 0) {
        fprintf(stderr, _("Errors: %zu\n"), __G->error_count);
        termination_status |= TS_ERROR;
    }
    free(__G->user_name);
    for (int re_idx = 0; re_idx < __G->re_idx; re_idx++)
        free(__G->re[re_idx]);
    for (int ere_idx = 0; ere_idx < __G->ere_idx; ere_idx++)
        free(__G->ere[ere_idx]);
    free(__G->threads);
    exit(termination_status);
}
/**
 * @brief Sorts the output of the program using an external sort command.
 *
 * This function sets up a pipeline to sort the output of the program using
 * an external sort command. It forks a child process to execute the sort
 * command and redirects the output of the main program to the sort command.
 *
 * @param __G Pointer to the GlobalContext structure containing configuration
 *            and state information.
 * @param argc The number of arguments in argv.
 * @param argv An array of strings representing the arguments to be passed to
 *             the sort command.
 *
 * @return Returns 0 on success, or a non-zero value on failure.
 */
int sort_lf_output(GlobalContext *__G, int argc, char **argv) {
    char *eargv[MAX_ARGS];
    int eargc = 0;
    char arg_str[6][64] = {{0}};
    if (__G->f_colors == false) {
        strnz__cpy(arg_str[eargc++], "sort", 63);
        if (__G->rthreads > 0)
            ssnprintf(arg_str[eargc++], MAXLEN - 1, "--parallel=%d", __G->rthreads);
        if (__G->sbuffer[0] != '\0')
            ssnprintf(arg_str[eargc++], MAXLEN - 1, "--buffer-size=%s", __G->sbuffer);
        if (__G->sort_reverse)
            strnz__cpy(arg_str[eargc++], "-r", 63);
    } else {
        char *shell = getenv("SHELL");
        strnz__cpy(arg_str[eargc++], shell, 63);
        strnz__cpy(arg_str[eargc++], "-c", 63);
        strnz__cpy(arg_str[eargc++], "lfsort", 63);
        if (__G->rthreads > 0)
            ssnprintf(arg_str[eargc++], MAXLEN - 1, "--parallel=%d", __G->rthreads);
        if (__G->sbuffer[0] != '\0')
            ssnprintf(arg_str[eargc++], MAXLEN - 1, "--buffer-size=%s", __G->sbuffer);
        if (__G->sort_reverse)
            strnz__cpy(arg_str[eargc++], "-r", 63);
    }
    for (int i = 0; i < eargc; i++)
        eargv[i] = arg_str[i];
    eargv[eargc] = nullptr;
    setenv("LC_ALL", "C", 1); // Set locale to C for consistent sorting
    int wstatus;
    int fds[2];
    pipe(fds); // Create the pipes
    pid_t pid1 = fork();
    if (pid1 == 0) { // Child process
        // Child's STDIN will be redirected to the read end of the pipe, so that the
        // sort process will read the output of lf from the pipe.
        // Close the write end of the pipe in the child
        close(fds[1]);
        dup2(fds[0], STDIN_FILENO); // Clone child's read pipe to STDIN_FILENO
        close(fds[0]);              // Close the original read end of the pipe
        execvp(eargv[0], eargv);    // Execute the sort command
        fprintf(stderr, _("Failed to execute sort: %s\n"), strerror(errno));
        return TS_ERROR;
    }
    fclose(stdout);
    dup2(fds[1], STDOUT_FILENO);         // Clone write pipe to STDOUT_FILENO
    stdout = fdopen(STDOUT_FILENO, "w"); // Reopen STDOUT as a stream
    setvbuf(stdout, NULL, _IOLBF, 0);    //  line buffering
    run_lf(__G, argc, argv);
    fclose(stdout);
    close(fds[1]);
    wait(&wstatus);
    return 0;
}
/**
 * @brief Outputs debug information based on the provided arguments and the
 *        current configuration.
 *
 * @param __G Pointer to the GlobalContext structure containing configuration
 *            and state information.
 * @param argc The number of arguments in argv.
 * @param argv An array of strings representing the arguments to be output.
 */
void debug_out(GlobalContext *__G, int argc, char **argv) {
    int len = 0;
    int i;
    bool addspace_before = false;
    if (!(__G->disp_level_mask & log_level_meta[LL_CONFIG].bits))
        return;
    for (i = 0; i < argc; i++)
        fprintf(stderr, "argv[%d]=%s\n", i, argv[i]);
    // "1-CONFIG, 2-INFO, 3-ERROR, 4-DEBUG, 5-CYCLE, E-ENQUEUE
    // D-DEQUEUE, C-COUNT_ERRORS, A-ALL, T-THREADS, O-ONLY_ERRORS"
    // "12345EDCAO"
    fprintf(stderr, "\n");
    fprintf(stderr, "%s\n\n", LF_VERSION);
    fprintf(stderr, "%s\n", _("Display Log Level"));
    fprintf(stderr, _("  C-config       %s\n"),
            __G->disp_level_mask & log_level_meta[LL_CONFIG].bits ? _("true")
                                                                  : _("|    false"));
    fprintf(stderr, _("  I-info         %s\n"),
            __G->disp_level_mask & log_level_meta[LL_INFO].bits ? _("true") : _("|    false"));
    fprintf(stderr, _("  E-errors       %s\n"),
            __G->disp_level_mask & log_level_meta[LL_ERROR].bits ? _("true") : _("|    false"));
    fprintf(stderr, _("  4-debug        %s\n"),
            __G->disp_level_mask & log_level_meta[LL_DEBUG].bits ? _("true") : _("|    false"));
    fprintf(stderr, _("  Y-cycle        %s\n"),
            __G->disp_level_mask & log_level_meta[LL_CYCLE].bits ? _("true") : _("|    false"));
    fprintf(stderr, _("  B-badlink      %s\n"),
            __G->disp_level_mask & log_level_meta[LL_BADLINK].bits ? _("true") : _("|    false"));
    fprintf(stderr, _("  N-enqueue      %s\n"),
            __G->disp_level_mask & log_level_meta[LL_ENQUEUE].bits ? _("true")
                                                                   : _("|    false"));
    fprintf(stderr, _("  D-dequeue      %s\n"),
            __G->disp_level_mask & log_level_meta[LL_DEQUEUE].bits ? _("true")
                                                                   : _("|    false"));
    fprintf(stderr, _("  A-all          %s\n"),
            __G->disp_level_mask & log_level_meta[LL_ALL].bits ? _("true")
                                                               : _("|    false"));
    fprintf(stderr, _("  O-only errors  %s\n"),
            __G->disp_level_mask & log_level_meta[LL_ONLY_ERRORS].bits ? _("true")
                                                                       : _("|    false"));
    fprintf(stderr, _("  T-threads      %s\n"),
            __G->disp_level_mask & log_level_meta[LL_THREADS].bits ? _("true")
                                                                   : _("|    false"));
    fprintf(stderr, _("  S-spin_count   %s\n"),
            __G->disp_level_mask & log_level_meta[LL_THREADS].bits ? _("true")
                                                                   : _("|    false"));
    fprintf(stderr, _("  G-staging      %s\n"),
            __G->disp_level_mask & log_level_meta[LL_THREADS].bits ? _("true")
                                                                   : _("|    false"));
    fprintf(stderr, _("  f_colors       %s\n"),
            __G->f_colors ? _("true") : _("|    false"));
    fprintf(stderr, "\n");
    fprintf(stderr, _("Search directory: %s\n\n"), __G->base_path);
    fprintf(
        stderr,
        _("File types preceeded by an asterisk (\"*\") will be included:\n\n"));
    fprintf(stderr, _("  LF type        DT type\n"));
    print_file_type(__G->include_types, LF_FIFO, DT_FIFO,
                    _("FIFO    p-named pipe"));
    print_file_type(__G->include_types, LF_CHR, DT_CHR,
                    _("CHR     c-character device"));
    print_file_type(__G->include_types, LF_DIR, DT_DIR, _("DIR     d-directory"));
    print_file_type(__G->include_types, LF_BLK, DT_BLK,
                    _("BLK     b-block device"));
    print_file_type(__G->include_types, LF_REG, DT_REG,
                    _("REG     f-regular file"));
    print_file_type(__G->include_types, LF_LNK, DT_LNK,
                    _("LINK    l-symbolic link"));
    print_file_type(__G->include_types, LF_SOCK, DT_SOCK, _("SOCK    s-socket"));
    print_file_type(__G->include_types, LF_NONE, 0,
                    _("UNKNOWN u-unknown"));
    fprintf(stderr, "\n");
    fprintf(
        stderr,
        _("xtypes preceeded by an asterisk (\"*\") will be included:\n\n"));
    fprintf(stderr, _("  LF type        DT type\n"));
    print_file_type(__G->include_xtypes, LF_FIFO, DT_FIFO,
                    _("FIFO    p-named pipe"));
    print_file_type(__G->include_xtypes, LF_CHR, DT_CHR,
                    _("CHR     c-character device"));
    print_file_type(__G->include_xtypes, LF_DIR, DT_DIR, _("DIR     d-directory"));
    print_file_type(__G->include_xtypes, LF_BLK, DT_BLK,
                    _("BLK     b-block device"));
    print_file_type(__G->include_xtypes, LF_REG, DT_REG,
                    _("REG     f-regular file"));
    print_file_type(__G->include_xtypes, LF_LNK, DT_LNK,
                    _("LINK    l-symbolic link"));
    print_file_type(__G->include_xtypes, LF_SOCK, DT_SOCK, _("SOCK    s-socket"));
    print_file_type(__G->include_xtypes, LF_NONE, 0,
                    _("UNKNOWN u-unknown"));
    fprintf(stderr, "\n");
    fprintf(stderr, "f->include_types  = %08b\n", __G->include_types);
    fprintf(stderr, "f->suppress_types = %08b\n", __G->suppress_types);
    fprintf(stderr, "\n");
    if (__G->flags & LF_USER)
        fprintf(stderr, _("User: %s (%ju)\n"), __G->user_name, __G->user_id);
    if (__G->include_perms) {
        if (__G->include_perms & LF_IXUSR)
            fprintf(stderr, _("    %08b Execute\n"), LF_IXUSR);
        if (__G->include_perms & LF_IWUSR)
            fprintf(stderr, _("    %08b Write\n"), LF_IWUSR);
        if (__G->include_perms & LF_IRUSR)
            fprintf(stderr, _("    %08b Read\n"), LF_IRUSR);
        if (__G->include_perms & LF_ISUID)
            fprintf(stderr, _("    %08b SETUID\n"), LF_ISUID);
        if (__G->include_perms & LF_ISGID)
            fprintf(stderr, _("    %08b SETGID\n"), LF_ISGID);
    }
    if (__G->flags & LF_REGEX) {
        for (int re_idx = 0; re_idx < __G->re_idx; re_idx++)
            fprintf(stderr, "Include regex[%d]: %s\n", re_idx, __G->re[re_idx]);
    }
    if (__G->flags & LF_EXC_REGEX)
        for (int ere_idx = 0; ere_idx < __G->ere_idx; ere_idx++)
            fprintf(stderr, "Exclude regex[%d]: %s\n", ere_idx, __G->ere[ere_idx]);
    char *file_event_type[] = {"access", "birth", "change", "modify"};
    if (__G->after) {
        char buf1[32];
        char buf2[32];
        format_local_timestamp(__G->after, buf1, sizeof(buf1));
        format_date_time_delta(__G->after, buf2, sizeof(buf2));
        fprintf(stderr, _("%s after %s, %s, %lu\n"), file_event_type[__G->after_event], buf1, buf2, __G->after);
    }
    if (__G->before) {
        char buf1[32];
        char buf2[32];
        format_local_timestamp(__G->before, buf1, sizeof(buf1));
        format_date_time_delta(__G->before, buf2, sizeof(buf2));
        fprintf(stderr, _("%s before %s, %s, %lu\n"), file_event_type[__G->before_event], buf1, buf2, __G->before);
    }
    if (__G->file_size_min) {
        const char *units[] = {"b", "Kb", "Mb", "Gb", "Tb", "Pb", "Eb"};
        off_t size = __G->file_size_min;
        i = 0;
        while (size >= 1024 && i < 6) {
            size /= 1024;
            i++;
        }
        char buffer[32];
        ssnprintf(buffer, 32, "%ld %s", size, units[i]);
        fprintf(stderr, _("Minimum file size: %s\n"), buffer);
    }
    if (__G->max_depth == 0)
        fprintf(stderr, _("Max depth 0 (unlimited)\n\n"));
    else
        fprintf(stderr, _("Max depth %d\n\n"), __G->max_depth);
    if (__G->ignore_case)
        fprintf(stderr, _("Ignore case in regex matching.\n"));
    if (__G->include_hidden)
        fprintf(stderr, _("Include hidden files.\n"));
    if (__G->follow_links)
        fprintf(stderr, _("Follow symbolic links.\n"));
    if (__G->sort)
        fprintf(stderr, _("Sort output in ascending order.\n"));
    if (__G->sort_reverse)
        fprintf(stderr, _("Sort output in reverse order.\n"));
    fprintf(stderr, "QueueNodes: %d, size: %zu, arena: %zu Kb\n", QUEUE_NODES, sizeof(QueueNode), sizeof(QueueNode) * QUEUE_NODES / 1024);
    return;
}
/**
 * @brief Initializes the lf program, including regex compilation, logging, and
 *        thread setup.
 *
 * @param __G Pointer to the global context structure.
 * @param argc Argument count from the command line.
 * @param argv Argument vector from the command line.
 * @return true if initialization is successful, false otherwise.
 */
bool run_lf(GlobalContext *__G, int argc, char **argv) {
    if (__G->disp_level_mask || __G->file_level_mask)
        __G->f_logging = true;

    LogCtx x_log_ctx = {
        .start_nsec = 0,
        .start_sec = 0,
        .p_int_nsec = 0,
        .p_int_sec = 0,
        .record[0] = '\0',
    };
    LogCtx *log_ctx = &x_log_ctx;
    if (__G->include_types)
        __G->suppress_types = __G->include_types ^ 0xff;
    if (__G->include_xtypes)
        __G->suppress_xtypes = __G->include_xtypes ^ 0xff;
    __G->include_hidden = !(__G->flags & LF_HIDE);
    int reti = 0;
    if ((__G->file_level_mask & log_level_meta[LL_BADLINK].bits) ||
        (__G->disp_level_mask & log_level_meta[LL_BADLINK].bits))
        __G->badlink_check = true;
    if ((__G->file_level_mask & log_level_meta[LL_CYCLE].bits) ||
        (__G->disp_level_mask & log_level_meta[LL_CYCLE].bits))
        __G->cycle_check = true;
    __G->reg_flags = REG_EXTENDED;
    if (__G->ignore_case)
        __G->reg_flags |= REG_ICASE;
    if (__G->flags & LF_REGEX) {
        for (int re_idx = 0; re_idx < __G->re_idx; re_idx++) {
            reti = regcomp(&__G->compiled_re[re_idx], __G->re[re_idx], __G->reg_flags);
            if (reti) {
                ssnprintf(__G->log_record, MAX_LOG_REC_LEN - 1,
                          _("__G->re: '%s' Invalid pattern\n"), __G->re[re_idx]);
                if (__G->f_logging)
                    lf_log(LL_ERROR, "%s", __G->log_record);
                regfree(&__G->compiled_re[re_idx]);
                return false;
            }
        }
    }
    if (__G->flags & LF_EXC_REGEX) {
        for (int ere_idx = 0; ere_idx < __G->ere_idx; ere_idx++) {
            reti = regcomp(&__G->compiled_ere[ere_idx], __G->ere[ere_idx], __G->reg_flags);
            if (reti) {
                ssnprintf(__G->log_record, MAX_LOG_REC_LEN - 1,
                          _("__G->ere: '%s' Invalid pattern\n"), __G->ere[ere_idx]);
                if (__G->f_logging)
                    lf_log(LL_ERROR, "%s", __G->log_record);
                regfree(&__G->compiled_ere[ere_idx]);
                return false;
            }
        }
    }
    if (__G->disp_level_mask & log_level_meta[LL_CONFIG].bits) {
        debug_out(__G, argc, argv);
        exit(EXIT_SUCCESS);
    }
    termination_status = TS_SUCCESS;
    int rc = 0;
    struct stat sb;
    rc = stat(__G->base_path, &sb);
    if (rc != 0)
        return false;
    if (__G->f_logging)
        lf_log(LL_INFO, "Initializing lf Memory");
    atomic_init(&__G->enqueue_pos, 0);
    atomic_init(&__G->dequeue_pos, 0);
    atomic_init(&__G->shut_down, 0);
    if (!global_arena_create(__G)) {
        termination_status = TS_ERROR;
        goto endlf;
    }
    atomic_init(&__G->thread_id, 0);
    // 4. Resolve the root path string and stat details to populate slot 0
    if (stat(__G->base_path, &sb) == -1) {
        perror("Failed to stat base_path");
        global_arena_destroy(__G);
        termination_status = TS_ERROR;
        goto endlf;
    }
    if (!S_ISDIR(sb.st_mode)) {
        ssnprintf(__G->log_record, MAX_LOG_REC_LEN - 1,
                  _("Warning: Base path '%s' is not a directory. No "
                    "files will be found."),
                  __G->base_path);
        fprintf(stderr, "%s", __G->log_record);
        if (__G->f_logging)
            lf_log(LL_ERROR, "%s", __G->log_record);
        termination_status = TS_ERROR;
        goto endlf;
    }
    if (__G->f_logging)
        lf_log(LL_INFO, _("Root path: %s"), __G->base_path);
    // Push the root node into the queue arena
    push_root_node(__G, sb.st_dev, sb.st_ino);
    if (__G->f_logging)
        lf_log(LL_INFO, _("Starting threads"));
    __G->threads = calloc(__G->nthreads, sizeof(pthread_t));
    if (!__G->threads) {
        if (__G->f_logging)
            lf_log(LL_ERROR, _("Out of memory allocating threads"));
        fprintf(stderr, _("Out of memory allocating threads\n"));
        goto endlf;
    }
    for (int i = 0; i < __G->nthreads; i++) {
        rc = pthread_create(&__G->threads[i], NULL, worker, __G);
        if (rc != 0) {
            if (__G->f_logging)
                lf_log(LL_ERROR, _("Error: Unable to create thread %d"), rc);
            fprintf(stderr, _("Error: Unable to create thread %d"), rc);
            __G->shut_down = 1;
            termination_status = TS_ERROR;
            goto endlf;
        }
    }
endlf:
    if (__G->f_logging)
        lf_log(LL_INFO, "Waiting for threads to finish...");
    for (int i = 0; i < __G->nthreads; i++)
        pthread_join(__G->threads[i], NULL);
    // rc = pthread_mutex_destroy(&__G->output_mutex);
    // if (rc != 0)
    //     perror(_("Mutex destroy failed"));
    if (__G->flags & LF_REGEX) {
        for (int re_idx = 0; re_idx < __G->re_idx; re_idx++)
            regfree(&__G->compiled_re[re_idx]);
    }
    if (__G->flags & LF_EXC_REGEX) {
        for (int ere_idx = 0; ere_idx < __G->ere_idx; ere_idx++)
            regfree(&__G->compiled_ere[ere_idx]);
    }
    global_arena_destroy(__G);
    return true;
}
/**
 * @brief Create a global arena for queue nodes.
 *
 * This function allocates memory for a global arena that will hold queue nodes
 * used in the directory traversal. It initializes the arena and sets up the
 * necessary fields for each queue node, including their sequence numbers and
 * next free indices.
 *
 * @param __G Pointer to the global context containing the arena information.
 * @return true if the arena was successfully created, false otherwise.
 */
bool global_arena_create(GlobalContext *__G) {
    __G->arena_bytes = sizeof(QueueNode) * QUEUE_NODES;
    __G->arena = mmap(NULL, __G->arena_bytes, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (__G->arena == MAP_FAILED) {
        perror(_("mmap failed to reserve queue arena memory"));
        return false;
    }
    __G->queue = (QueueNode *)__G->arena;
#ifdef DEBUG_STRUCT
    rmet_log("__G->queue",
             &__G->queue,
             __G->arena_bytes);
#endif
    for (size_t i = 0; i < QUEUE_NODES; i++) {
        atomic_init(&__G->ring[i].sequence, i);
        __G->queue[i].next_free = (uint32_t)(i + 1);
    }
    atomic_init(&__G->queue[QUEUE_NODES - 1].next_free, INVALID_NODE);
    atomic_init(&__G->free_head, 0);
    return true;
}
/**
 * @brief Push the root node into the queue arena.
 *
 * This function initializes the root node of the directory traversal and
 * enqueues it into the global queue. It sets up the necessary fields for the
 * root node, including its device ID, inode number, and name length.
 *
 * @param __G Pointer to the global context containing the queue information.
 * @param dev The device ID of the root directory.
 * @param ino The inode number of the root directory.
 */
void push_root_node(GlobalContext *__G, dev_t dev, ino_t ino) {
    uint32_t root_idx = node_alloc(__G);
    QueueNode root_node = {
        .parent_idx = NO_PARENT,
        .child_dirs_remaining = 1,
        .depth = 0,
        .dev = dev,
        .name_len = strlen(__G->base_path),
        .ino = ino,
    };
    memcpy(root_node.name, __G->base_path, root_node.name_len);
    __G->queue_idx = root_idx;
    atomic_init(&__G->active_tasks, 1);
    mpmc_enqueue(__G, &root_node, __G->base_path, strlen(__G->base_path));
    atomic_init(&__G->queue[0].child_dirs_remaining, 1);
    return;
}
/**
 * @brief Destroy the global arena and release allocated memory.
 *
 * This function checks if the global arena has been allocated and, if so,
 * releases the memory using munmap. It ensures that the arena is properly
 * cleaned up to prevent memory leaks.
 *
 * @param __G Pointer to the global context containing the arena information.
 */
void global_arena_destroy(GlobalContext *__G) {
    if (!__G->arena)
        return;
    munmap(__G->arena, __G->arena_bytes);
}
/**
 * @brief Lock a futex.
 *
 * This function attempts to lock a futex by atomically changing its value from
 * 0 to 1. If the futex is already locked (value is 1), it marks it as contended
 * (value 2) and waits for it to become available using the FUTEX_WAIT syscall.
 *
 * @param futex Pointer to the atomic uint32_t representing the futex.
 */
static inline void futex_lock(_Atomic uint32_t *futex) {
    uint32_t c = 0;
    // Fast path: uncontended lock (0 -> 1), zero syscalls
    if (atomic_compare_exchange_strong_explicit(futex, &c, 1,
                                                memory_order_acquire, memory_order_relaxed)) {
        return;
    }
    // Slow path: mark as contended (2) and sleep in kernel
    if (c != 2) {
        c = atomic_exchange_explicit(futex, 2, memory_order_acquire);
    }
    while (c != 0) {
        syscall(SYS_futex, futex, FUTEX_WAIT | FUTEX_PRIVATE_FLAG, 2, NULL, NULL, 0);
        c = atomic_exchange_explicit(futex, 2, memory_order_acquire);
    }
}
/**
 * @brief Unlock a futex.
 *
 * This function unlocks a futex by decrementing its value. If the previous
 * value was 1, it indicates that no other threads were waiting, and the
 * function returns without making a syscall. If the previous value was not 1,
 * it sets the futex to 0 and wakes up one waiting thread using the FUTEX_WAKE
 * syscall.
 *
 * @param futex Pointer to the atomic uint32_t representing the futex.
 */
static inline void futex_unlock(_Atomic uint32_t *futex) {
    // Fast path: if state was 1, nobody was waiting; skip FUTEX_WAKE syscall
    if (atomic_fetch_sub_explicit(futex, 1, memory_order_release) != 1) {
        atomic_store_explicit(futex, 0, memory_order_release);
        syscall(SYS_futex, futex, FUTEX_WAKE | FUTEX_PRIVATE_FLAG, 1, NULL, NULL, 0);
    }
}
/**
 * @brief Write the entire buffer to stdout with locking.
 *
 * This function writes the entire buffer to stdout using a direct write()
 * call. It uses a futex for locking to ensure that only one thread can write
 * to stdout at a time, preventing interleaved output from multiple threads.
 * It ensures that all bytes are written, handling partial writes and
 * interruptions.
 *
 * @param __G Pointer to the global context containing the output futex.
 * @param buf Pointer to the buffer containing data to be written.
 * @param len The length of the buffer in bytes.
 */
static inline void write_all_stdout(GlobalContext *__G, const char *buf, size_t len) {
    if (len == 0)
        return;

    futex_lock(&__G->output_futex);
    size_t written = 0;
    while (written < len) {
        ssize_t n = write(STDOUT_FILENO, buf + written, len - written);
        if (n <= 0) {
            if (n < 0 && errno == EINTR)
                continue;
            break;
        }
        written += (size_t)n;
    }

    futex_unlock(&__G->output_futex);
}
/**
 * @brief Write the entire buffer to stdout without locking.
 *
 * This function writes the entire buffer to stdout using a direct write()
 * call. It does not use any locking mechanism, making it suitable for
 * scenarios where thread safety is not a concern. It ensures that all bytes
 * are written, handling partial writes and interruptions.
 *
 * @param __G Pointer to the global context (unused).
 * @param buf Pointer to the buffer containing data to be written.
 * @param len The length of the buffer in bytes.
 */
static inline void fast_write_all_stdout(const char *buf, size_t len) {
    if (len == 0)
        return;
    size_t written = 0;
    while (written < len) {
        ssize_t n = write(STDOUT_FILENO, buf + written, len - written);
        if (n <= 0) {
            if (n < 0 && errno == EINTR)
                continue;
            break;
        }
        written += (size_t)n;
    }
}

/**
 * @brief Flush the thread-local output buffer to stdout.
 *
 * This function checks if the thread-local output buffer is non-empty and
 * flushes its contents to stdout using a direct write() call. It ensures that
 * the buffer is cleared after flushing.
 *
 * @param __G Pointer to the global context (unused).
 * @param __tl Pointer to the thread-local context containing the output buffer.
 */
void flush_output_buffer(GlobalContext *__G, ThreadLocal *__tl) {
    (void)__G;
    if (__tl->output_buffer == nullptr || __tl->output_buffer->len == 0)
        return;

    // Direct write() to STDOUT_FILENO: zero user-space mutexes, zero glibc double-buffering!
    // (If outputting to a slow TTY and you want strict line-group atomicity,
    //  wrap ONLY write_all_stdout in __G->output_mutex.)
    char output_buffer[128];
    memcpy(output_buffer, __tl->output_buffer->data, 128);
    if (__G->fast_output)
        fast_write_all_stdout(__tl->output_buffer->data,
                              __tl->output_buffer->len);
    else
        write_all_stdout(__G, __tl->output_buffer->data, __tl->output_buffer->len);
    __tl->output_buffer->len = 0;
}
/**
 * @brief Append a path to the thread-local output buffer with color formatting.
 *
 * This function appends a given path to the thread-local output buffer, applying
 * color formatting based on the file type. It handles optional appending of a
 * trailing slash and ensures that the path is followed by a newline character.
 * If the buffer is full, it flushes the buffer to stdout before appending.
 *
 * @param __G Pointer to the global context (unused).
 * @param __tl Pointer to the thread-local context containing the output buffer.
 * @param path The path string to append.
 * @param path_len The length of the path string.
 * @return true if the path was successfully appended, false otherwise.
 */
bool append_output_buffer_with_color(GlobalContext *__G, ThreadLocal *__tl,
                                     const char *path, size_t path_len) {
    if (__tl->output_buffer == nullptr) {
        fprintf(stderr, "Error: output_buffer is null\n");
        return false;
    }
    if (path == nullptr) {
        fprintf(stderr, "Error: path is null\n");
        return false;
    }
    bool append_slash = (__tl->effective_type == DT_DIR);

    // Split already-stripped `path` into `dir_disp` and `name`
    // e.g. "src/main.c" -> dir_disp="src" (len 3), name="main.c" (len 6)
    // e.g. "main.c"     -> dir_disp="" (len 0),    name="main.c" (len 6)

    size_t name_len = __tl->d_name_len;
    const char *name = __tl->d_name;
    size_t dir_disp_len = 0;
    bool has_trailing_slash_in_dir = false;

    if (path_len > name_len) {
        dir_disp_len = path_len - name_len;
        if (dir_disp_len > 1 && path[dir_disp_len - 1] == '/') {
            dir_disp_len--; // exclude '/' so we print '/' inside or outside color cleanly
            has_trailing_slash_in_dir = true;
        } else if (dir_disp_len == 1 && path[0] == '/') {
            // Root directory "/": dir_disp is "/" (len 1), no extra separator needed
            has_trailing_slash_in_dir = false;
        }
    }

    // Look up entry color via d_type + sb + fstatat(dir_fd)
    const char *file_code = lookup_entry_color(&__G->dc, __tl, __tl->effective_type);
    size_t file_code_len = file_code ? strlen(file_code) : 0;

    // Exact byte count
    size_t dir_code_len = __tl->dir_code_len;
    size_t sep_slash = has_trailing_slash_in_dir ? 1 : 0;
    size_t dir_seg_len = 0;
    if (dir_disp_len > 0) {
        dir_seg_len = (dir_code_len > 0)
                          ? (2 + dir_code_len + 1 + dir_disp_len + sep_slash + 4)
                          : (dir_disp_len + sep_slash);
    }

    size_t tail_slash = append_slash ? 1 : 0;
    size_t file_seg_len = (file_code_len > 0)
                              ? (2 + file_code_len + 1 + name_len + tail_slash + 4 + 1)
                              : (name_len + tail_slash + 1);

    size_t line_len = dir_seg_len + file_seg_len;

    if (__tl->output_buffer->len + line_len > sizeof(__tl->output_buffer->data))
        flush_output_buffer(__G, __tl);

    char *dst = __tl->output_buffer->data + __tl->output_buffer->len;

    if (dir_disp_len > 0) {
        if (dir_code_len > 0) {
            memcpy(dst, "\033[", 2);
            dst += 2;
            memcpy(dst, __tl->dir_code, dir_code_len);
            dst += dir_code_len;
            *dst++ = 'm';
            memcpy(dst, path, dir_disp_len);
            dst += dir_disp_len;
            if (sep_slash)
                *dst++ = '/';
            memcpy(dst, "\033[0m", 4);
            dst += 4;
        } else {
            memcpy(dst, path, dir_disp_len);
            dst += dir_disp_len;
            if (sep_slash)
                *dst++ = '/';
        }
    }

    if (file_code_len > 0) {
        memcpy(dst, "\033[", 2);
        dst += 2;
        memcpy(dst, file_code, file_code_len);
        dst += file_code_len;
        *dst++ = 'm';
        memcpy(dst, name, name_len);
        dst += name_len;
        if (tail_slash)
            *dst++ = '/';
        memcpy(dst, "\033[0m", 4);
        dst += 4;
        *dst++ = __G->line_terminator;
    } else {
        memcpy(dst, name, name_len);
        dst += name_len;
        if (tail_slash)
            *dst++ = '/';
        *dst++ = __G->line_terminator;
    }

    __tl->output_buffer->len += line_len;
    return true;
}
/**
 * @brief Append a path to the thread-local output buffer.
 *
 * This function appends a given path to the thread-local output buffer. If the
 * buffer is full, it flushes the buffer to stdout before appending. It also
 * handles optional appending of a trailing slash and ensures that the path is
 * followed by a newline character.
 *
 * @param __G Pointer to the global context (unused).
 * @param __tl Pointer to the thread-local context containing the output buffer.
 * @param path The path string to append.
 * @param path_len The length of the path string.
 * @param append_slash Whether to append a trailing slash after the path.
 * @return true if the path was successfully appended, false otherwise.
 */
bool append_output_buffer(GlobalContext *__G, ThreadLocal *__tl, const char *path, size_t path_len, bool append_slash) {
    size_t line_len = path_len + (append_slash ? 1 : 0) + 1;
    if (__tl->output_buffer->len + line_len > sizeof(__tl->output_buffer->data))
        flush_output_buffer(__G, __tl);
    char *dst = __tl->output_buffer->data + __tl->output_buffer->len;
    memcpy(dst, path, path_len);
    dst += path_len;
    if (append_slash)
        *dst++ = '/';
    *dst++ = __G->line_terminator;
    __tl->output_buffer->len += line_len;
    return true;
}

/**
 * @brief Allocate a free QueueNode from the global arena.
 *
 * This function attempts to allocate a free QueueNode from the global arena
 * using a lock-free approach. It uses atomic operations to ensure thread safety
 * and handles contention by spinning until a free node is available or the pool
 * is exhausted.
 *
 * @param __G Pointer to the global context.
 * @return The index of the allocated QueueNode, or INVALID_NODE if the pool is
 *         exhausted.
 */
static inline uint32_t node_alloc(GlobalContext *__G) {
    uint64_t head = atomic_load_explicit(&__G->free_head, memory_order_acquire);
    while (true) {
        uint32_t idx = (uint32_t)head;
        if (idx == INVALID_NODE) {
            return INVALID_NODE; // Pool exhausted
        }
        uint32_t next = atomic_load_explicit(&__G->queue[idx].next_free, memory_order_relaxed);
        uint64_t tag = (head >> 32) + 1;
        uint64_t new_head = (tag << 32) | next;
        uint32_t free_head = atomic_compare_exchange_weak_explicit(
            &__G->free_head, &head, new_head,
            memory_order_acquire, memory_order_relaxed);
        if (free_head)
            return idx;
#if defined(__x86_64__)
        __builtin_ia32_pause();
#endif
    }
}
/**
 * @brief Allocate multiple free QueueNodes from the global arena in bulk.
 *
 * This function attempts to allocate multiple free QueueNodes from the global
 * arena in a single atomic operation. It uses atomic operations to ensure thread
 * safety and handles contention by spinning until enough free nodes are
 * available or the pool is exhausted.
 *
 * @param __G Pointer to the global context.
 * @param count The number of QueueNodes to allocate.
 * @param out_indices An array to store the indices of the allocated QueueNodes.
 * @return true if the requested number of nodes were successfully allocated,
 *         false if there were not enough free nodes available.
 */
static inline bool node_alloc_bulk(GlobalContext *__G, uint32_t count, uint32_t *out_indices) {
    uint64_t head = atomic_load_explicit(&__G->free_head, memory_order_acquire);
    while (true) {
        uint32_t curr = (uint32_t)head;
        for (uint32_t i = 0; i < count; i++) {
            if (unlikely(curr == INVALID_NODE)) {
                return false; // Not enough free nodes; nothing popped so no rollback needed!
            }
            out_indices[i] = curr;
            curr = atomic_load_explicit(&__G->queue[curr].next_free, memory_order_relaxed);
        }

        uint64_t tag = (head >> 32) + 1;
        uint64_t new_head = (tag << 32) | curr;
        if (likely(atomic_compare_exchange_weak_explicit(&__G->free_head, &head, new_head, memory_order_acquire, memory_order_relaxed))) {
            return true;
        }
#if defined(__x86_64__)
        __builtin_ia32_pause();
#endif
    }
}
/**
 * @brief Free a previously allocated QueueNode back to the global arena.
 *
 * This function returns a previously allocated QueueNode back to the global
 * arena, making it available for future allocations. It uses atomic operations
 * to ensure thread safety and handles contention by spinning until the node is
 * successfully returned to the free list.
 *
 * @param __G Pointer to the global context.
 * @param idx The index of the QueueNode to be freed.
 */
static inline void node_free(GlobalContext *__G, uint32_t idx) {
    uint64_t head = atomic_load_explicit(&__G->free_head, memory_order_relaxed);
    while (true) {
        atomic_store_explicit(&__G->queue[idx].next_free, (uint32_t)head, memory_order_release);
        uint64_t tag = (head >> 32) + 1;
        uint64_t new_head = (tag << 32) | idx;
        if (atomic_compare_exchange_weak_explicit(
                &__G->free_head, &head, new_head,
                memory_order_release, memory_order_relaxed)) {
            return;
        }
#if defined(__x86_64__)
        __builtin_ia32_pause();
#endif
    }
}
/**
 * @brief Free multiple previously allocated QueueNodes back to the global arena in bulk.
 *
 * This function returns multiple previously allocated QueueNodes back to the global
 * arena in a single operation, making them available for future allocations. It uses
 * atomic operations to ensure thread safety and handles contention by spinning until
 * the nodes are successfully returned to the free list.
 *
 * @param __G Pointer to the global context.
 * @param indices An array of indices of the QueueNodes to be freed.
 * @param count The number of QueueNodes to be freed.
 */
static inline void node_free_bulk(GlobalContext *__G, const uint32_t *indices, uint32_t count) {
    if (unlikely(count == 0))
        return;

    // Link nodes locally (zero atomics, zero contention)
    for (uint32_t i = 0; i < count - 1; i++) {
        atomic_store_explicit(&__G->queue[indices[i]].next_free, indices[i + 1], memory_order_relaxed);
    }

    uint32_t first = indices[0];
    uint32_t last = indices[count - 1];
    uint64_t head = atomic_load_explicit(&__G->free_head, memory_order_relaxed);
    while (true) {
        atomic_store_explicit(&__G->queue[last].next_free, (uint32_t)head, memory_order_relaxed);
        uint64_t tag = (head >> 32) + 1;
        uint64_t new_head = (tag << 32) | first;
        if (likely(atomic_compare_exchange_weak_explicit(&__G->free_head, &head, new_head, memory_order_release, memory_order_relaxed))) {
            return;
        }
#if defined(__x86_64__)
        __builtin_ia32_pause();
#endif
    }
}
/**
 * @brief Enqueue a QueueNode into the MPMC ring buffer.
 *
 * This function attempts to enqueue a single QueueNode into the MPMC ring buffer.
 * It uses atomic operations to ensure thread safety and handles contention by
 * spinning for a limited number of attempts before yielding the CPU.
 *
 * @param __G Pointer to the global context.
 * @param node Pointer to the QueueNode to be enqueued.
 * @param path The path associated with the QueueNode.
 * @param len The length of the path string.
 * @return true if the node was successfully enqueued, false if the queue is full or
 *         if contention could not be resolved within the spin limit.
 */
bool mpmc_enqueue(GlobalContext *__G, QueueNode *node, const char *path, size_t len) {
    uint32_t pos = atomic_load_explicit(&__G->enqueue_pos, memory_order_relaxed);
    int spin_count = 0;
    const int SPIN_LIMIT = 8;
    while (true) {
        uint32_t seq = atomic_load_explicit(&__G->ring[pos & QUEUE_MASK].sequence,
                                            memory_order_acquire);
        intptr_t diff = (intptr_t)seq - (intptr_t)pos;
        if (likely(diff == 0)) { // Success
            if (atomic_compare_exchange_weak_explicit(&__G->enqueue_pos, &pos, pos + 1, memory_order_acquire, memory_order_relaxed))
                break;
        } else if (unlikely(diff < 0)) { // Queue full
            return false;
        } else { // Contended, try again
            pos = atomic_load_explicit(&__G->enqueue_pos, memory_order_relaxed);
        }
        if (unlikely(++spin_count > SPIN_LIMIT))
            return false;
        else {
            if (unlikely(spin_count > SPIN_LIMIT / 2))
                sched_yield();
        }
#if defined(__x86_64__)
        __builtin_ia32_pause();
#endif
    }
    __G->queue[pos] = *node;
    memcpy(&__G->queue[pos].name, path, len);
    atomic_store_explicit(&__G->ring[pos].sequence,
                          pos + 1, memory_order_release);
    atomic_thread_fence(memory_order_release);
    return true;
}
/**
 * @brief Enqueue multiple QueueNodes into the MPMC ring buffer in bulk.
 *
 * This function attempts to enqueue multiple QueueNodes into the MPMC ring buffer
 * in a single operation. It uses atomic operations to ensure thread safety and
 * handles contention by spinning for a limited number of attempts before yielding
 * the CPU. The function first allocates the required nodes, populates them, and
 * then reserves the necessary ring slots for publishing.
 *
 * @param __G Pointer to the global context.
 * @param __tl Pointer to the thread-local context containing the nodes to be enqueued.
 * @return true if all nodes were successfully enqueued, false if there was not enough
 *         space in the queue or if contention could not be resolved within the spin limit.
 */
bool mpmc_bulk_enqueue(GlobalContext *__G, ThreadLocal *__tl) {
    uint32_t count = __tl->stage_idx;
    if (unlikely(count == 0)) {
        return true;
    }
    uint32_t allocated_indices[STAGE_NODES];
    // 1. Atomically allocate all 'count' nodes in a single CAS (no rollback loop needed)
    if (unlikely(!node_alloc_bulk(__G, count, allocated_indices))) {
        return false;
    }
    // 2. Populate nodes (purely thread-local writes, zero atomics/branches
    // inside)
    for (uint32_t i = 0; i < count; i++) {
        uint32_t idx = allocated_indices[i];
        QueueNode *dst = &__G->queue[idx];
        QueueNode *src = &__tl->stage[i];
        dst->parent_idx = src->parent_idx;
        dst->depth = src->depth;
        dst->dev = src->dev;
        dst->ino = src->ino;
        dst->name_len = src->name_len;
        memcpy(dst->name, src->name, src->name_len + 1);
        atomic_init(&dst->child_dirs_remaining, 1);
    }
    // 3. Reserve 'count' ring slots in one fetch_add and publish
    uint32_t start_pos = atomic_fetch_add_explicit(&__G->enqueue_pos, count, memory_order_relaxed);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t pos = start_pos + i;
        RingSlot *slot = &__G->ring[pos & QUEUE_MASK];
        while (unlikely(atomic_load_explicit(&slot->sequence, memory_order_acquire) != pos)) {
#if defined(__x86_64__)
            __builtin_ia32_pause();
#else
            sched_yield();
#endif
        }
        slot->node_idx = allocated_indices[i];
        atomic_store_explicit(&slot->sequence, pos + 1, memory_order_release);
    }
    futex_wake_workers(__G, (int)count);
    return true;
}

bool mpmc_dequeue(GlobalContext *__G, uint32_t *q_pos) {
    uint32_t pos = atomic_load_explicit(&__G->dequeue_pos, memory_order_relaxed);
    int spin_count = 0;
    while (true) {
        if (unlikely(atomic_load_explicit(&__G->shut_down, memory_order_relaxed))) {
            return false;
        }
        RingSlot *slot = &__G->ring[pos & QUEUE_MASK];
        uint32_t seq = atomic_load_explicit(&slot->sequence, memory_order_acquire);
        intptr_t diff = (intptr_t)seq - (intptr_t)(pos + 1);

        if (likely(diff == 0)) {
            if (likely(atomic_compare_exchange_weak_explicit(
                    &__G->dequeue_pos, &pos, pos + 1,
                    memory_order_relaxed, memory_order_relaxed))) {
                *q_pos = slot->node_idx;
                atomic_store_explicit(&slot->sequence, pos + QUEUE_NODES, memory_order_release);
                return true;
            }
            // CAS failed: 'pos' was automatically updated by compare_exchange_weak!
            // Do NOT reload dequeue_pos here; immediately retry with the updated 'pos'.
            spin_count = 0;
            continue;
        }
        if (unlikely(diff < 0)) {
            uint32_t active_tasks = atomic_load_explicit(&__G->active_tasks, memory_order_acquire);
            if (unlikely(active_tasks == 0)) {
                uint32_t check_pos = atomic_load_explicit(&__G->dequeue_pos, memory_order_acquire);
                uint32_t check_seq = atomic_load_explicit(
                    &__G->ring[check_pos & QUEUE_MASK].sequence, memory_order_acquire);
                if ((intptr_t)check_seq - (intptr_t)(check_pos + 1) < 0) {
                    atomic_store_explicit(&__G->shut_down, 1, memory_order_release);
                    futex_wake_workers(__G, INT32_MAX); // Wake sleeping workers so they exit cleanly
                    return false;
                }
            }
            if (likely(++spin_count < 256)) {
#if defined(__x86_64__)
                __builtin_ia32_pause();
#endif
            } else {
                uint32_t epoch = atomic_load_explicit(&__G->work_epoch, memory_order_acquire);
                atomic_fetch_add_explicit(&__G->waiting_workers, 1, memory_order_acq_rel);
                uint32_t shut_down = atomic_load_explicit(&__G->shut_down, memory_order_acquire);
                active_tasks = atomic_load_explicit(&__G->active_tasks, memory_order_acquire);
                if (likely(!shut_down && active_tasks > 0)) {
                    futex_wait_epoch(__G, epoch);
                }
                atomic_fetch_sub_explicit(&__G->waiting_workers, 1, memory_order_relaxed);
                spin_count = 0;
            }
        }
        pos = atomic_load_explicit(&__G->dequeue_pos, memory_order_relaxed);
    }
}
/**
 * @brief Worker thread function for processing directory nodes.
 *
 * This function is executed by each worker thread. It dequeues directory nodes
 * from the global queue, reconstructs their paths, and processes them using the
 * finder function. It also manages thread-local resources and handles shutdown
 * conditions.
 *
 * @param arg Pointer to the global context passed to the thread.
 * @return NULL upon completion.
 */
void *worker(void *arg) {
    GlobalContext *__G = (GlobalContext *)arg;
    ThreadLocal __tl;
    __tl.stage_arena_size = sizeof(QueueNode) * STAGE_NODES;
    void *stage_arena = mmap(NULL, __tl.stage_arena_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    __tl.stage_arena = stage_arena;
    __tl.stage = (QueueNode *)__tl.stage_arena;
    __tl.stage_idx = 0;
    __tl.thread_id = atomic_fetch_add_explicit(&__G->thread_id, 1, memory_order_relaxed);
    __tl.stx_cached = false;
    char dir_buf[DIR_BUF_SIZE];
    __tl.dir_buf = dir_buf;
    __tl.f_colors = false;
    if (__G->f_colors == true) {
        __tl.f_colors = __G->f_colors;
        __tl.dir_code = __G->dir_code;
        __tl.dir_code_len = strlen(__tl.dir_code);
    }
    OutputBuffer output_buffer;
    __tl.output_buffer = &output_buffer;
    __tl.output_buffer->len = 0;
    // size_t x = sizeof(OutputBuffer);
    // OutputBuffer *output_buffer = (OutputBuffer
    // *)malloc(sizeof(OutputBuffer));
    // void *output_buffer = mmap(NULL, OUTPUT_BUF_SIZE, PROT_READ | PROT_WRITE,
    // MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    uint32_t q_pos = 0;
    char path[MAX_PATH_LEN];
    __tl.path = path;
    struct statx stx = {0};
    __tl.stx = &stx;
    __tl.ext_uppercase = false;
    LogCtx log_ctx = {};
    __tl.log_ctx = log_ctx;
    log_ctx.thread_id = __tl.thread_id;
    if (__G->f_logging && __G->log_fd == -1)
        initialize_timer(__G, &log_ctx);
    else
        initialize_thread_timer(__G, &log_ctx);
    while (1) {
        if (mpmc_dequeue(__G, &q_pos) == false) {
            break;
        }
        atomic_thread_fence(memory_order_acquire);
        __tl.queue_idx = q_pos;
        uint32_t cum_path_len = __G->queue[q_pos].name_len;
        uint32_t parent_idx = __G->queue[q_pos].parent_idx;
        while (parent_idx != NO_PARENT) {
            cum_path_len += __G->queue[parent_idx].name_len + 1;
            parent_idx = __G->queue[parent_idx].parent_idx;
        }
        if (unlikely(cum_path_len >= MAX_PATH_LEN)) {
            atomic_fetch_sub_explicit(&__G->active_tasks, 1, memory_order_relaxed);
            continue;
        }
        uint32_t write_cursor = cum_path_len;
        write_cursor -= __G->queue[q_pos].name_len;
        memcpy(&__tl.path[write_cursor],
               &__G->queue[q_pos].name, __G->queue[q_pos].name_len);
        __tl.path[cum_path_len] = '\0';
#ifdef DEBUGX
        fprintf(stderr, "line: %d, %s, T%lu, dequeued path %s\n", __LINE__, __func__, __tl.thread_id, __tl.path);
#endif
        parent_idx = __G->queue[q_pos].parent_idx;
        while (parent_idx != NO_PARENT) {
            write_cursor -= 1;
            __tl.path[write_cursor] = '/';
            __tl.path_len = __G->queue[parent_idx].name_len;
            write_cursor -= __tl.path_len;
            memcpy(&__tl.path[write_cursor],
                   &__G->queue[parent_idx].name,
                   __G->queue[parent_idx].name_len);
            parent_idx = __G->queue[parent_idx].parent_idx;
        }
        // #ifdef DEBUGZ
        // fprintf(stderr, "line: %d, %s, T%lu constructed path %s\n", __LINE__,
        // __func__, __tl.thread_id, __tl.path);
        // #endif
        __tl.parent_path_len = cum_path_len;
        finder(__G, &__tl);
        release_directory_chain(__G, q_pos);
        if (atomic_fetch_sub_explicit(&__G->active_tasks, 1, memory_order_acq_rel) == 1) {
            atomic_store_explicit(&__G->shut_down, 1, memory_order_release);
            futex_wake_workers(__G, INT32_MAX);
        }
    }
    flush_output_buffer(__G, &__tl);
    // munmap(&output_buffer->data, OUTPUT_BUF_SIZE);
    munmap(stage_arena, __tl.stage_arena_size);
    return NULL;
}
/**
 * @brief Release the directory chain after processing a directory node.
 *
 * This function walks up the directory chain from the given queue position,
 * decrementing the child_dirs_remaining count for each directory. If a
 * directory's count reaches zero, it is freed and the function continues to
 * its parent. This ensures that directories are properly released after their
 * contents have been processed.
 *
 * @param __G Pointer to the global context.
 * @param q_pos The queue position of the directory node to release.
 */
static inline void release_directory_chain(GlobalContext *__G, uint32_t q_pos) {
    uint32_t curr = q_pos;
    while (curr != NO_PARENT) {
        // Atomically decrement and inspect the value BEFORE subtraction
        uint32_t prev = atomic_fetch_sub_explicit(
            &__G->queue[curr].child_dirs_remaining, 1, memory_order_acq_rel);
        if (prev == 1) {
            // Count just hit 0: no children remain and this directory is finished.
            // Read parent_idx BEFORE releasing the slot to a producer!
            uint32_t parent = __G->queue[curr].parent_idx;
            node_free(__G, curr);
            curr = parent;
        } else {
            break;
        }
    }
}
/**
 * @brief Process a directory node by reading its entries and enqueuing child directories.
 *
 * This function opens the directory specified in the thread-local context,
 * reads its entries, and processes each entry. It filters out certain entries,
 * retrieves metadata if necessary, and enqueues child directories for further
 * processing. It also handles errors and logging as needed.
 *
 * @param __G Pointer to the global context.
 * @param __tl Pointer to the thread-local context containing the directory path.
 * @return NULL upon completion.
 */
void *finder(GlobalContext *__G, ThreadLocal *__tl) {
    long nread;
    struct linux_dirent64 *entry;
    dev_t unfollowed_dev = 0, followed_dev = 0, effective_dev = 0;
    ino_t unfollowed_ino = 0, followed_ino = 0, effective_ino = 0;
    int rc;
    LogCtx *log_ctx = &__tl->log_ctx;
    __tl->stage_idx = 0;
    struct open_how how = {
        .flags = O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOATIME,
        .mode = 0};
    how.resolve = RESOLVE_NO_MAGICLINKS;
    if (likely(!__G->follow_links))
        how.resolve |= RESOLVE_NO_SYMLINKS;
    if (unlikely(__G->xdev))
        how.resolve |= RESOLVE_NO_XDEV;
    __tl->dir_fd = openat2(AT_FDCWD, __tl->path, &how, sizeof(struct open_how));
    if (unlikely(__tl->dir_fd == -1 && errno == 1)) {
        how.flags &= ~(O_NOATIME);
        __tl->dir_fd = openat2(AT_FDCWD, __tl->path, &how, sizeof(struct open_how));
    }
    if (unlikely(__tl->dir_fd == -1)) {
        if (__G->f_logging) {
            lf_log(LL_ERROR, "OPEN_FAIL,%s,%s", __tl->path, strerror(errno));
        } else {
            if (errno == EACCES || errno == EPERM || errno == ENOENT || errno == ENOTDIR) {
                atomic_fetch_add(&__G->error_count, 1);
                fprintf(stderr, "OPEN_FAIL,%s,%d:%s\n", __tl->path, errno, strerror(errno));
                flush_output_buffer(__G, __tl);
            }
        }
        return NULL;
    }
    while (1) {
        nread = getdents64(__tl->dir_fd, __tl->dir_buf, DIR_BUF_SIZE);
        if (unlikely(nread == -1)) {
            atomic_fetch_add(&__G->error_count, 1);
            if (__G->f_logging)
                lf_log(LL_ERROR, "READDIR_FAIL,%s,%s", __tl->path, strerror(errno));
            break;
        }
        if (unlikely(nread == 0))
            break;
        for (size_t bpos = 0; bpos < (size_t)nread;) {
            entry = (struct linux_dirent64 *)(__tl->dir_buf + bpos);
            //
            // --- linux_dirent64 nofollow ------------------------
            //
            // char d_type = *(__tl->dir_buf + bpos + entry->d_reclen - 1);
            bpos += entry->d_reclen;
            __tl->effective_type = entry->d_type;
            __tl->unfollowed_type = entry->d_type;
            __tl->d_name_len = strlen(entry->d_name);
            __tl->stx_cached = false;
            if (unlikely(__tl->effective_type == DT_DIR)) {
                if (unlikely(entry->d_name[0] == '.')) {
                    if (entry->d_name[1] == '\0')
                        continue;
                    if (entry->d_name[1] == '.' && entry->d_name[2] == '\0')
                        continue;
                    if (!__G->include_hidden)
                        continue;
                }
            }
            if (unlikely(__tl->unfollowed_type == DT_LNK && (__G->follow_links ||
                                                             __G->cycle_check ||
                                                             __G->badlink_check ||
                                                             __G->include_xtypes))) {
                //
                // --- statx nofolow ---------------------------------
                //
                // get the device and inode of the symlink for cycle detection
                int flags = AT_SYMLINK_NOFOLLOW | AT_STATX_DONT_SYNC;
                if (statx(__tl->dir_fd, entry->d_name, flags, STATX_BASIC_STATS | STATX_BTIME, __tl->stx) == -1) {
                    atomic_fetch_add(&__G->error_count, 1);
                    lf_log(LL_ERROR, "STATX_FAIL,%s/%s,%s\n", __tl->path, entry->d_name, strerror(errno));
                    continue;
                }
                __tl->stx_cached = true;
                unfollowed_dev = makedev(__tl->stx->stx_dev_major, __tl->stx->stx_dev_minor);
                unfollowed_ino = __tl->stx->stx_ino;
                __tl->unfollowed_type = mode_to_dtype(__tl->stx->stx_mode);
                // get the target metadata
                if (S_ISLNK(__tl->stx->stx_mode)) {
                    flags = AT_STATX_DONT_SYNC;
                    //
                    // --- statx folow ---------------------------------
                    //
                    if (statx(__tl->dir_fd, entry->d_name, flags, STATX_BASIC_STATS | STATX_BTIME, __tl->stx) == 0) {
                        __tl->stx_cached = true;
                        effective_dev = makedev(__tl->stx->stx_dev_major, __tl->stx->stx_dev_minor);
                        effective_ino = __tl->stx->stx_ino;
                        __tl->effective_type = mode_to_dtype(__tl->stx->stx_mode);
                    } else {
                        // error 2: No such file or directory
                        char test_dbg[128];
                        ssnprintf(test_dbg, 128, "%d: %s", errno, strerror(errno));
                        if (__G->only_errors) {
                            if (__G->badlink_check && errno == ENOENT) {
                                build_path(__tl, entry->d_name);
                                print_file(__G, __tl);
                            } else if (__G->cycle_check && errno == ELOOP) {
                                build_path(__tl, entry->d_name);
                                print_file(__G, __tl);
                            }
                        } else {
                            atomic_fetch_add(&__G->error_count, 1);
                            lf_log(LL_ERROR, "STATX_FAIL,%s/%s,%s\n", __tl->path, entry->d_name, strerror(errno));
                            if (errno == ELOOP)
                                __tl->unfollowed_errno = ELOOP;
                        }
                        effective_dev = unfollowed_dev;
                        effective_ino = unfollowed_ino;
                    }
                } else {
                    effective_dev = unfollowed_dev;
                    effective_ino = unfollowed_ino;
                    __tl->effective_type = __tl->unfollowed_type;
                }
            }
            if (__tl->effective_type == DT_DIR) {
                __tl->depth = __G->queue[__tl->queue_idx].depth + 1;
                bool cycle_found = false;
                // --- include_xtypes
                if (unlikely(__tl->unfollowed_type == DT_LNK &&
                             (__G->follow_links ||
                              __G->cycle_check || __G->include_xtypes))) {
                    // get the target path of the symlink for cycle detection
                    char target_path[MAX_PATH_LEN];
                    int len = readlinkat(__tl->dir_fd, entry->d_name, target_path, sizeof(target_path) - 1);
                    if (len < 0) {
                        target_path[0] = '\0';
                        atomic_fetch_add_explicit(&__G->error_count, 1,
                                                  memory_order_relaxed);
                        if (__G->only_errors && __G->badlink_check) {
                            build_path(__tl, entry->d_name);
                            print_file(__G, __tl);
                            __tl->path[__tl->parent_path_len] = '\0';
                        } else {
                            lf_log(LL_ERROR, "READLINK_FAIL,%s/%s,%s",
                                   __tl->path, entry->d_name, strerror(errno));
                        }
                    }
                    // CYCLE Backtrack verification
                    // Catch any cycles ELOOP didn't catch above
                    uint32_t current_parent_idx = __tl->queue_idx;
                    while (current_parent_idx != NO_PARENT) {
                        QueueNode *ancestor = &__G->queue[current_parent_idx];
                        if (effective_dev == ancestor->dev &&
                            effective_ino == ancestor->ino) {
                            cycle_found = true;
                            break;
                        }
                        current_parent_idx = __G->queue->parent_idx;
                    }
                    if (cycle_found) {
                        atomic_fetch_add_explicit(&__G->error_count, 1,
                                                  memory_order_relaxed);
                        if (!__G->only_errors) {
                            lf_log(LL_CYCLE, "Target item: dev: %lu, ino: %lu, Name: %s/%s",
                                   effective_dev, effective_ino, __tl->path, entry->d_name);
                        }
                        build_path(__tl, entry->d_name);
                        print_file(__G, __tl);
                        __tl->path[__tl->parent_path_len] = '\0';
                    }
                    if (!__G->follow_links)
                        continue;
                    if (cycle_found)
                        __tl->effective_type = DT_REG;
                }

                if (likely((__G->max_depth == 0 || __tl->depth < __G->max_depth) &&
                           !cycle_found)) {
                    if (unlikely(__tl->stage_idx >= STAGE_NODES - 1))
                        flush_stage_buffer(__G, __tl);
                    __tl->d_name = entry->d_name;
#ifdef DEBUGT
                    fprintf(stderr, "line: %d, %s, T%lu, path %s, d_name %s, __tl->stage_idx %lu\n", __LINE__, __func__, __tl->thread_id, __tl->path, entry->d_name, __tl->stage_idx);
#endif
                    QueueNode *stage = &__tl->stage[__tl->stage_idx];
                    stage->parent_idx = __tl->queue_idx;
                    stage->depth = __tl->depth;
                    stage->child_dirs_remaining = 1;
                    stage->dev = effective_dev;
                    stage->ino = effective_ino;
                    stage->name_len = __tl->d_name_len;
                    memcpy(stage->name, __tl->d_name, __tl->d_name_len);
                    stage->name[__tl->d_name_len] = '\0';
                    __tl->stage_idx++;
                }
            }
            if (unlikely(entry->d_name[0] == '.')) {
                if (!__G->include_hidden && !__G->hidden_only)
                    continue;
            } else {
                if (unlikely(__G->hidden_only))
                    continue;
            }
            if (unlikely(!__G->only_errors)) {
                if (unlikely(__G->f_ino)) {
                    if (entry->d_ino != __G->ino) {
                        continue;
                    }
                    build_path(__tl, entry->d_name);
                    if (__G->delete_ino) {
                        if (rmrf_stack_safe(AT_FDCWD, __tl->path) == -1) {
                            atomic_fetch_add(&__G->error_count, 1);
                            lf_log(LL_ERROR, "DELETE_FAIL,%s/%s,%s", __tl->path, entry->d_name, strerror(errno));
                        } else {
                            lf_log(LL_INFO, "DELETE_SUCCESS,%s/%s", __tl->path, entry->d_name);
                        }
                    }
                    print_file(__G, __tl);
                    break;
                }
                build_path(__tl, entry->d_name);
                print_file(__G, __tl);
                __tl->path[__tl->parent_path_len] = '\0';
            }
        }
    }
    close(__tl->dir_fd);
    flush_output_buffer(__G, __tl);
    if (likely(__tl->stage_idx > 0))
        flush_stage_buffer(__G, __tl);
    return NULL;
}

uint8_t dtype_to_lf_type_mask(uint8_t d_type) {
    switch (d_type) {
    case DT_UNKNOWN:    // 0
        return LF_NONE; // 0b00000000
    case DT_FIFO:       // 1
        return LF_FIFO; // 0b00000001
    case DT_CHR:        // 2
        return LF_CHR;  // 0b00000010
    case DT_DIR:        // 4
        return LF_DIR;  // 0b00000100
    case DT_BLK:        // 6
        return LF_BLK;  // 0b00001000
    case DT_REG:        // 10
        return LF_REG;  // 0b00010000
    case DT_LNK:        // 12
        return LF_LNK;  // 0b00100000
    case DT_SOCK:       // 14
        return LF_SOCK; // 0b01000000
    default:
        return LF_NONE; // 0b00000000
    }
}

uint8_t mode_to_lf_type_mask(mode_t mode) {
    switch (mode & S_IFMT) {
    case S_IFIFO:
        return LF_FIFO;
    case S_IFCHR:
        return LF_CHR;
    case S_IFDIR:
        return LF_DIR;
    case S_IFBLK:
        return LF_BLK;
    case S_IFREG:
        return LF_REG;
    case S_IFLNK:
        return LF_LNK;
    case S_IFSOCK:
        return LF_SOCK;
    default:
        return LF_NONE;
    }
}

uint8_t mode_to_dtype(mode_t mode) {
    switch (mode & S_IFMT) {
    case S_IFIFO:
        return DT_FIFO;
    case S_IFCHR:
        return DT_CHR;
    case S_IFDIR:
        return DT_DIR;
    case S_IFBLK:
        return DT_BLK;
    case S_IFREG:
        return DT_REG;
    case S_IFLNK:
        return DT_LNK;
    case S_IFSOCK:
        return DT_SOCK;
    default:
        return DT_UNKNOWN; // Unknown type
    }
}

/** @brief Resolve effective type
     __G->follow_links == true - dereference symlinks
     __G->follow_links == false - AT_SYMLINK_NOFOLLOW */
uint16_t resolve_effective_type(int dir_fd, const char *name, uint8_t d_type, bool follow, struct statx *stx_cache, bool *stx_cached) {
    // Fast path: non-symlinks with known d_type never change when followed
    if (d_type != DT_UNKNOWN && d_type != DT_LNK)
        return dtype_to_lf_type_mask(d_type);
    // Fast path: unfollowed symlink needs no syscall
    if (d_type == DT_LNK && !follow)
        return LF_LNK;
    // follow_links == true && (d_type == DT_UNKNOWN | DT_LNK)
    int flags = follow ? 0 : AT_SYMLINK_NOFOLLOW;
    if (!stx_cached)
        if (statx(dir_fd, name, flags, STATX_BASIC_STATS | STATX_BTIME, stx_cache) == 0)
            *stx_cached = true;
    if (stx_cached)
        return mode_to_lf_type_mask(stx_cache->stx_mode);
    // If following a symlink failed (ENOENT, ELOOP, ENOTDIR, EACCES),
    // falls back to treating the entry itself as a symlink ('l')
    if (follow && d_type == DT_LNK)
        return LF_LNK;
    return 0; // Unstatable entry
}

/**
 * @brief Flush the stage buffer by enqueuing staged directory nodes into the global queue.
 *
 * This function takes the staged directory nodes in the thread-local context and
 * attempts to enqueue them into the global MPMC queue. It updates the active task
 * count and child directory counts accordingly. If the enqueue operation fails,
 * it rolls back the counts and logs an error if logging is enabled.
 *
 * @param __G Pointer to the global context.
 * @param __tl Pointer to the thread-local context containing the staged nodes.
 */
void flush_stage_buffer(GlobalContext *__G, ThreadLocal *__tl) {
    LogCtx *log_ctx = &__tl->log_ctx;
    atomic_fetch_add_explicit(&__G->active_tasks, __tl->stage_idx, memory_order_relaxed);
    atomic_fetch_add_explicit(&__G->queue[__tl->queue_idx].child_dirs_remaining, __tl->stage_idx, memory_order_relaxed);
    if (mpmc_bulk_enqueue(__G, __tl) == false) {
        atomic_fetch_sub_explicit(&__G->queue[__tl->queue_idx].child_dirs_remaining, __tl->stage_idx, memory_order_relaxed);
        atomic_fetch_sub_explicit(&__G->active_tasks, __tl->stage_idx, memory_order_relaxed);
        atomic_fetch_add_explicit(&__G->error_count, 1, memory_order_relaxed);
        if (__G->f_logging)
            lf_log(LL_ERROR, "STAGE_ENQUEUE_FAIL,%s", __tl->path);
    }
    __tl->stage_idx = 0;
}
/**
 * @brief Build the full path for a file or directory entry.
 *
 * This function constructs the full path for a given file or directory entry
 * by appending the entry's name to the parent path stored in the thread-local
 * context. It updates the path length and ensures the path is null-terminated.
 *
 * @param __tl Pointer to the thread-local context containing the parent path.
 * @param file_name The name of the file or directory entry to append.
 */
void build_path(ThreadLocal *__tl, char *file_name) {
    __tl->path_len = __tl->parent_path_len;
    __tl->path[__tl->path_len++] = '/';
    if (__tl->f_colors)
        memcpy(__tl->parent_path, __tl->path, __tl->parent_path_len);
    __tl->d_name = file_name;
    memcpy(__tl->path + __tl->path_len, file_name, __tl->d_name_len);
    __tl->path_len += __tl->d_name_len;
    __tl->path[__tl->path_len] = '\0';
}
/**
 * @brief Print the file or directory entry based on the filtering criteria.
 *
 * This function checks various filtering criteria such as type, regex patterns,
 * ownership, permissions, modification time, and size. If the entry passes all
 * filters, it increments the file count and appends the entry to the output buffer.
 *
 * @param __G Pointer to the global context containing filtering criteria.
 * @param __tl Pointer to the thread-local context containing the entry's path and metadata.
 * @return true if the entry was printed (added to output), false otherwise.
 */
int print_file(GlobalContext *__G, ThreadLocal *__tl) {
    TerminationStatus regex_status = TS_SUCCESS;
    LogCtx *log_ctx = &__tl->log_ctx;
    int stx_flags = AT_STATX_DONT_SYNC;
    int stx_mask = STATX_BASIC_STATS | STATX_BTIME;
    uint8_t file_type_mask = 0;
    uint8_t file_xtype_mask = 0;
    char tmp_dbg_str[128];
    char *tmp_dbg = tmp_dbg_str;
    while (1) {
        if (unlikely(__G->include_types)) {
            if (__G->follow_links)
                file_type_mask = dtype_to_lf_type_mask(__tl->effective_type);
            else
                file_type_mask = dtype_to_lf_type_mask(__tl->unfollowed_type);
            ssnprintf(tmp_dbg, 128, "sup: %08b, file: %08b", __G->suppress_types, file_type_mask);
            if (unlikely(__G->suppress_types & file_type_mask))
                break;
        }
        if (unlikely(__G->include_xtypes)) {
            if (__G->follow_links)
                file_xtype_mask = dtype_to_lf_type_mask(__tl->unfollowed_type);
            else
                file_xtype_mask = dtype_to_lf_type_mask(__tl->effective_type);
            ssnprintf(tmp_dbg, 128, "sup: %08b, file: %08b", __G->suppress_xtypes, file_xtype_mask);
            if (unlikely(__G->suppress_xtypes & file_xtype_mask))
                break;
        }
        // followed_type_mask = dtype_to_lf_type_mask(__tl->followed_type);
        // unfollowed_type_mask = dtype_to_lf_type_mask(__tl->unfollowed_type);
        // fprintf(stderr, "%25s x_mask: %08b, fol: %08b, unfol: %08b\n",
        // __tl->path, __G->include_xtypes, followed_type_mask,
        // unfollowed_type_mask);
        //
        // Exclude regex non-match
        if (unlikely(__G->flags & LF_REGEX)) {
            regex_status &= ~TS_MATCH;
            for (int re_idx = 0; re_idx < __G->re_idx; re_idx++) {
                if (regexec(&__G->compiled_re[re_idx], __tl->path, 0, NULL, 0) == REG_NOMATCH)
                    continue;
                regex_status |= TS_MATCH;
                break;
            }
            if (!(regex_status & TS_MATCH))
                break;
        }
        // Exclude regex match
        if (unlikely(__G->flags & LF_EXC_REGEX)) {
            regex_status &= ~TS_MATCH;
            for (int ere_idx = 0; ere_idx < __G->ere_idx; ere_idx++) {
                if (regexec(&__G->compiled_ere[ere_idx], __tl->path, 0, NULL, 0) == 0) {
                    regex_status |= TS_MATCH;
                    break;
                }
                continue;
            }
            if (regex_status & TS_MATCH)
                break;
        }
        //  Ownership
        if (unlikely(__G->flags & LF_USER)) {
            if (!__tl->stx_cached && statx(__tl->dir_fd, __tl->path, stx_flags, stx_mask, __tl->stx) == -1) {
                atomic_fetch_add(&__G->error_count, 1);
                if (__G->f_logging) {
                    lf_log(LL_ERROR, "STATX_FAIL,%s,%s", __tl->path, strerror(errno));
                    break;
                }
            } else {
                __tl->stx_cached = true;
                if (__tl->stx->stx_uid != __G->user_id)
                    break;
            }
        }
        // Permissions
        if (unlikely(__G->include_perms)) {
            if (!__tl->stx_cached && statx(__tl->dir_fd, __tl->path, stx_flags, stx_mask, __tl->stx) == -1) {
                atomic_fetch_add(&__G->error_count, 1);
                if (__G->f_logging) {
                    lf_log(LL_ERROR, "STATX_FAIL,%s,%s", __tl->path, strerror(errno));
                    break;
                }
            } else {
                __tl->stx_cached = true;
                if ((__G->include_perms & LF_IRUSR) && !(__tl->stx->stx_mode & S_IRUSR))
                    break;
                else if ((__G->include_perms & LF_IWUSR) &&
                         !(__tl->stx->stx_mode & S_IWUSR))
                    break;
                else if ((__G->include_perms & LF_IXUSR) &&
                         !(__tl->stx->stx_mode & S_IXUSR))
                    break;
                else if ((__G->include_perms & LF_ISUID) &&
                         !(__tl->stx->stx_mode & S_ISUID))
                    break;
                else if ((__G->include_perms & LF_ISGID) &&
                         !(__tl->stx->stx_mode & S_ISGID))
                    break;
            }
        }
        if (unlikely(__G->before)) {
            if (!__tl->stx_cached) {
                int flags = AT_STATX_DONT_SYNC;
                if (statx(0, __tl->path, stx_flags, stx_mask, __tl->stx) == -1) {
                    atomic_fetch_add(&__G->error_count, 1);
                    if (__G->f_logging) {
                        lf_log(LL_ERROR, "STATX_FAIL,%s,%s", __tl->path, strerror(errno));
                        break;
                    }
                } else
                    __tl->stx_cached = true;
            }
#ifdef DEBUG_TIME
            char before_str[128];
            format_dbg_time(__G->before, __G->before_event, before_str);
#endif
            if (__G->before_event == FE_ACCESS) {
                if (__tl->stx->stx_atime.tv_sec >= __G->before)
                    break;
            }
            if (__G->before_event == FE_BIRTH) {
                if ((__tl->stx->stx_mask & STATX_BTIME) == 0) {
                    atomic_fetch_add(&__G->error_count, 1);
                    if (__G->f_logging)
                        lf_log(LL_ERROR, "STATX_BTIME_NOT_SUPPORTED,%s/%s", __tl->path, __tl->d_name);
                    break;
                }
                if (__tl->stx->stx_btime.tv_sec >= __G->before)
                    break;
            } else if (__G->before_event == FE_CHANGE) {
                if (__tl->stx->stx_ctime.tv_sec >= __G->before)
                    break;
            } else if (__G->before_event == FE_MODIFY) {
#ifdef DEBUG_TIME
                char file_time_str[128];
                format_dbg_time(__tl->stx->stx_mtime.tv_sec, FE_MODIFY, file_time_str);
                char debug_comp_str[128];
                char *d = debug_comp_str;
                ssnprintf(debug_comp_str, 128, "f %ld %s b %ld %s",
                          __tl->stx->stx_mtime.tv_sec,
                          ">=",
                          __G->before,
                          __tl->stx->stx_mtime.tv_sec >= __G->before ? "NOT BEFORE" : "BEFORE");
#endif
                if (__tl->stx->stx_mtime.tv_sec >= __G->before)
                    break;
            }
        }
        if (unlikely(__G->after)) {
            if (!__tl->stx_cached) {
                if (statx(0, __tl->path, stx_flags, stx_mask, __tl->stx) == -1) {
                    atomic_fetch_add(&__G->error_count, 1);
                    if (__G->f_logging) {
                        lf_log(LL_ERROR, "STATX_FAIL,%s,%s", __tl->path, strerror(errno));
                        break;
                    }
                } else
                    __tl->stx_cached = true;
            }
#ifdef DEBUG_TIME
            char after_str[128];
            format_dbg_time(__G->after, __G->after_event, after_str);
#endif
            if (__G->after_event == FE_ACCESS) {
                if (__tl->stx->stx_atime.tv_sec >= __G->after)
                    break;
            }
            if (__G->after_event == FE_BIRTH) {
                if ((__tl->stx->stx_mask & STATX_BTIME) == 0) {
                    atomic_fetch_add(&__G->error_count, 1);
                    if (__G->f_logging)
                        lf_log(LL_ERROR, "STATX_BTIME_NOT_SUPPORTED,%s", __tl->path);
                    break;
                }
                if (__tl->stx->stx_btime.tv_sec <= __G->after)
                    break;
            } else if (__G->after_event == FE_CHANGE) {
                if (__tl->stx->stx_ctime.tv_sec <= __G->after)
                    break;
            } else if (__G->after_event == FE_MODIFY) {
#ifdef DEBUG_TIME
                char file_time_str[128];
                format_dbg_time(__tl->stx->stx_mtime.tv_sec, FE_MODIFY, file_time_str);
                char debug_comp_str[128];
                char *d = debug_comp_str;
                ssnprintf(debug_comp_str, 128, "f %ld %s a %ld %s",
                          __tl->stx->stx_mtime.tv_sec,
                          "<=",
                          __G->after,
                          __tl->stx->stx_mtime.tv_sec <= __G->after ? "NOT AFTER" : "AFTER");
#endif
                if (__tl->stx->stx_mtime.tv_sec <= __G->after)
                    break;
            }
        }
        if (unlikely(__G->file_size_min)) {
            if (!__tl->stx_cached && statx(__tl->dir_fd, __tl->path, stx_flags, stx_mask, __tl->stx) == -1) {
                atomic_fetch_add(&__G->error_count, 1);
                if (__G->f_logging) {
                    lf_log(LL_ERROR, "STATX_FAIL,%s,%s", __tl->path, strerror(errno));
                    break;
                }
            } else
                __tl->stx_cached = true;
            if (__tl->stx->stx_size <= (uint64_t)__G->file_size_min)
                break;
        }
        atomic_fetch_add(&__G->file_count, 1);
        char *path = __tl->path;
        size_t path_len = __tl->path_len;
        if (unlikely(__G->count_silently))
            break;
        if (unlikely(path_len > 2 && path[0] == '.' && path[1] == '/')) {
            path += 2;
            path_len -= 2;
        }
        if (likely(path_len > 0)) {
            if (unlikely(__tl->f_colors)) {
                // fprintf(stderr, "--->%s<--->%s<---\n", path, __tl->d_name);
                append_output_buffer_with_color(__G, __tl, path, path_len);
            } else
                append_output_buffer(__G, __tl, path, path_len,
                                     __tl->effective_type == DT_DIR);
        }
        break;
    }
    return true;
}

void format_dbg_time(time_t time, FileEvent event, char *dbg_str) {
    char buf1[32];
    char buf2[32];
    format_local_timestamp(time, buf1, sizeof(buf1));
    format_date_time_delta(time, buf2, sizeof(buf2));
    char *file_event_type[] = {"access", "birth", "change", "modify"};
    ssnprintf(dbg_str, 128, "%s: %s %s %ld", file_event_type[event], buf1, buf2, time);
}
/**
 * @brief Generate an ISO 8601 timestamp and store it in the log context.
 *
 * This function retrieves the current time, formats it according to the
 * specified ISO 8601 style (local or UTC), and stores the formatted timestamp
 * in the log context's time buffer. The timestamp is enclosed in square brackets.
 *
 * @param __G Pointer to the global context containing timestamp style settings.
 * @param log_ctx Pointer to the log context where the timestamp will be stored.
 */
void iso8601_timestamp(LogCtx *log_ctx, bool local) {
    char buf[64];
    time_t tm = time(NULL);
    struct tm *tp;
    if (local) {
        tp = localtime(&tm);
        strftime(buf, 64, _("%Y-%m-%dT%H:%M:%S%z"), tp);
    } else {
        tp = gmtime(&tm);
        strftime(buf, 64, _("%Y-%m-%dT%H:%M:%SZ"), tp);
    }
    ssnprintf(log_ctx->time_buf, 64, "[%s]", buf);
    return;
}
/**
 * @brief Precomputed table for fast conversion of numbers to strings.
 *
 * This table contains string representations of numbers from 0 to 99,
 * allowing for efficient conversion of two-digit numbers to their string
 * equivalents without the need for division or modulo operations.
 */
static const char DIV100_TABLE[] = "0001020304050607080910111213141516171819"
                                   "2021222324252627282930313233343536373839"
                                   "4041424344454647484950515253545556575859"
                                   "6061626364656667686970717273747576777879"
                                   "8081828384858687888990919293949596979899";
/**
 * @brief Macro to write a string to a buffer.
 *
 * This macro takes a pointer to a buffer and a string, and writes the string
 * to the buffer, advancing the pointer as it writes. It is used for efficient
 * string output in logging and timestamp generation.
 *
 * @param p Pointer to the buffer where the string will be written.
 * @param str The string to be written to the buffer.
 */
#define WRITE_STR(p, str)      \
    do {                       \
        const char *s = (str); \
        while (*s)             \
            *p++ = *s++;       \
    } while (0)
/**
 * @brief Write a three-digit unsigned integer to a buffer.
 *
 * This function takes a pointer to a buffer and a long integer value, and
 * writes the value as a three-digit string to the buffer. It uses the
 * precomputed DIV100_TABLE for efficient conversion of the last two digits.
 *
 * @param p Pointer to the buffer where the string will be written.
 * @param val The long integer value to be written as a three-digit string.
 * @return Pointer to the next position in the buffer after writing.
 */
static inline char *write_uint3d(char *p, long val) {
    long hundreds = val / 100;
    long remainder = val % 100;
    *p++ = (char)('0' + hundreds);
    *p++ = DIV100_TABLE[remainder * 2];
    *p++ = DIV100_TABLE[remainder * 2 + 1];
    return p;
}
/**
 * @brief Write a two-digit unsigned integer to a buffer.
 *
 * This function takes a pointer to a buffer and a long integer value, and
 * writes the value as a two-digit string to the buffer. It uses the
 * precomputed DIV100_TABLE for efficient conversion.
 *
 * @param p Pointer to the buffer where the string will be written.
 * @param val The long integer value to be written as a two-digit string.
 * @return Pointer to the next position in the buffer after writing.
 */
static inline char *write_uint2d(char *p, long val) {
    *p++ = DIV100_TABLE[val * 2];
    *p++ = DIV100_TABLE[val * 2 + 1];
    return p;
}
/**
 * @brief Write an interval in seconds to a buffer.
 *
 * This function takes a pointer to a buffer and a long integer value
 * representing an interval in seconds. It writes the value as a string
 * to the buffer. For values less than or equal to 99, it uses the
 * write_uint2d function for efficient conversion. For larger values,
 * it builds the string backwards and then copies it forward.
 *
 * @param p Pointer to the buffer where the string will be written.
 * @param val The long integer value representing the interval in seconds.
 * @return Pointer to the next position in the buffer after writing.
 */
static inline char *write_interval_sec(char *p, long val) {
    if (val <= 99) {
        return write_uint2d(p, val);
    }
    // Fallback loop for large intervals: builds string backwards, then copies
    // forward
    char temp[24];
    int i = 0;
    while (val > 0) {
        temp[i++] = (char)('0' + (val % 10));
        val /= 10;
    }
    // Reverse copy into the main buffer
    while (i > 0) {
        *p++ = temp[--i];
    }
    return p;
}
/**
 * @brief Initialize the timer for a thread's log context.
 *
 * This function retrieves the current time and sets the start time and
 * previous interval time in the log context based on the global context's
 * start time. It is used to establish a reference point for generating
 * timestamps in log entries for a specific thread.
 *
 * @param __G Pointer to the global context containing logging settings.
 * @param log_ctx Pointer to the log context where the timer will be initialized.
 */
void initialize_thread_timer(GlobalContext *__G, LogCtx *log_ctx) {
    struct timespec tp;
    clock_gettime(CLOCK_REALTIME, &tp);
    log_ctx->start_sec = __G->start_sec;
    log_ctx->start_nsec = __G->start_nsec;
    log_ctx->p_int_sec = tp.tv_sec;
    log_ctx->p_int_nsec = tp.tv_nsec;
}
/**
 * @brief Initialize the timer for logging purposes.
 *
 * This function retrieves the current time and sets the start time and
 * previous interval time in both the log context and the global context.
 * It is used to establish a reference point for generating timestamps
 * in log entries.
 *
 * @param __G Pointer to the global context containing logging settings.
 * @param log_ctx Pointer to the log context where the timer will be initialized.
 */
void initialize_timer(GlobalContext *__G, LogCtx *log_ctx) {
    struct timespec tp;
    clock_gettime(CLOCK_REALTIME, &tp);
    log_ctx->start_sec = tp.tv_sec;
    log_ctx->start_nsec = tp.tv_nsec;
    log_ctx->p_int_sec = tp.tv_sec;
    log_ctx->p_int_nsec = tp.tv_nsec;
    __G->start_sec = tp.tv_sec;
    __G->start_nsec = tp.tv_nsec;
    __G->p_int_sec = tp.tv_sec;
    __G->p_int_nsec = tp.tv_nsec;
}
/**
 * @brief Generate a timestamp for logging purposes.
 *
 * This function retrieves the current time, calculates the elapsed time
 * since the start of logging, and formats it into a timestamp string.
 * The timestamp includes both the current time and the interval since
 * the last log entry. The formatted timestamp is stored in the log context's
 * time buffer.
 *
 * @param log_ctx Pointer to the log context where the timestamp will be stored.
 */
void coders_timestamp(LogCtx *log_ctx) {
    struct timespec tp;
    clock_gettime(CLOCK_REALTIME, &tp);
    long cur_sec = (tp.tv_sec - log_ctx->start_sec) % 60;
    long cur_nsec = (tp.tv_nsec - log_ctx->start_nsec);
    long cur_ms = (cur_nsec / 1000000);
    long cur_us = (cur_nsec / 1000) % 1000;
    long cur_ns = cur_nsec % 1000;
#ifdef DEBUG_INTERVAL_LOGGING
    fprintf(
        stderr,
        "DEBUG: thread: %2ld, start_sec: %010ld, start_nsec: %09ld, tp.tv_sec: "
        "%010ld, tp.tv_nsec: %09ld, cur: %02ld.%03ld_%03ld_%03ld\n",
        log_ctx->thread_id, log_ctx->start_sec, log_ctx->start_nsec, tp.tv_sec,
        tp.tv_nsec, cur_sec, cur_ms, cur_us, cur_ns);
#endif
    // Interval calculation: time since last log entry
    long int_sec = tp.tv_sec - log_ctx->p_int_sec;
    long int_nsec = tp.tv_nsec - log_ctx->p_int_nsec;
    if (int_nsec < 0) {
        int_sec -= 1;
        int_nsec += 1000000000L;
    }
    long int_ms = (int_nsec / 1000000);
    long int_us = (int_nsec / 1000) % 1000;
    long int_ns = int_nsec % 1000;
#ifdef DEBUG_INTERVAL_LOGGING
    fprintf(
        stderr,
        "DEBUG: thread: %2ld, p_int_sec: %010ld, p_int_nsec: %09ld, tp.tv_sec: "
        "%010ld, tp.tv_nsec: %09ld, int: %02ld.%03ld_%03ld_%03ld\n",
        log_ctx->thread_id, log_ctx->p_int_sec, log_ctx->p_int_nsec, tp.tv_sec,
        tp.tv_nsec, int_sec, int_ms, int_us, int_ns);
#endif
    log_ctx->p_int_sec = tp.tv_sec;
    log_ctx->p_int_nsec = tp.tv_nsec;
#ifdef DEBUG_INTERVAL_LOGGING
    fprintf(stderr, "DEBUG: thread: %2ld, p_int_sec: %010ld, p_int_nsec: %09ld\n",
            log_ctx->thread_id, log_ctx->p_int_sec, log_ctx->p_int_nsec);
#endif
    char *p = log_ctx->time_buf;
    // --- Block 1: Current Time Timestamp ---
    *p++ = '[';
    p = write_uint2d(p, cur_sec);
    *p++ = '.';
    WRITE_STR(p, sgr_c[AC_YELLOW]);
    p = write_uint3d(p, cur_ms);
    *p++ = '_';
    p = write_uint3d(p, cur_us);
    *p++ = '_';
    p = write_uint3d(p, cur_ns);
    WRITE_STR(p, sgr_c[AC_RESET]);
    *p++ = ']';
    // --- Block 2: Interval Time Timestamp ---
    *p++ = '[';
    p = write_interval_sec(p, int_sec); // Handles arbitrary size safely
    *p++ = '.';
    WRITE_STR(p, sgr_c[AC_YELLOW]);
    p = write_uint3d(p, int_ms);
    *p++ = '_';
    p = write_uint3d(p, int_us);
    *p++ = '_';
    p = write_uint3d(p, int_ns);
    WRITE_STR(p, sgr_c[AC_RESET]);
    *p++ = ']';
    *p = '\0';
}
/**
 * @brief Open the log file for writing if it is not already open.
 *
 * This function checks if logging is enabled and if the log file descriptor
 * is valid. If the log file is not open, it constructs a log file name based
 * on the current timestamp and attempts to open it for writing. If the open
 * operation fails, an error message is printed to standard error and the
 * program exits.
 *
 * @param __G Pointer to the global context containing logging settings.
 * @param log_ctx Pointer to the log context for timestamping.
 * @param thread_id The ID of the current thread for logging purposes.
 */
void log_open(GlobalContext *__G, LogCtx *log_ctx, size_t thread_id) {
    bool local = true;
    if (__G->log_fd == -1) {
        char *user = getenv("USER");
        char tz_buf[16];
        char time_s[16];
        struct timespec tp;
        clock_gettime(CLOCK_REALTIME, &tp);
        log_ctx->start_sec = tp.tv_sec;
        log_ctx->start_nsec = tp.tv_nsec;
        log_ctx->p_int_sec = tp.tv_sec;
        log_ctx->p_int_nsec = tp.tv_nsec;
        __G->start_sec = tp.tv_sec;
        __G->start_nsec = tp.tv_nsec;
        __G->p_int_sec = tp.tv_sec;
        __G->p_int_nsec = tp.tv_nsec;
        struct tm *tm = local ? localtime(&tp.tv_sec) : gmtime(&tp.tv_sec);
        strftime(time_s, sizeof(time_s), "%Y%m%dT%H%M%S", tm);
        if (local) {
            strftime(tz_buf, sizeof(tz_buf), "%z", tm);
        } else {
            tz_buf[0] = 'Z';
            tz_buf[1] = '\0';
        }
        ssnprintf(__G->log_file_spec, MAXLEN - 1, "/tmp/%s_lf_%s%s.log", user,
                  time_s, tz_buf);
        __G->log_fd = open(__G->log_file_spec, O_WRONLY | O_CREAT | O_APPEND, 0o0644);
        if (__G->log_fd == -1) {
            ssnprintf(em0, MAXLEN - 1, _("Failed to open log file: %s"),
                      __G->log_file_spec);
            ssnprintf(em1, MAXLEN - 1, _("Error: %s"), strerror(errno));
            ssnprintf(em2, MAXLEN - 1, "%s: line: %d", __FILE__, __LINE__ - 4);
            ssnprintf(em3, MAXLEN - 1, _("remedy: delete %s and try again"),
                      __G->log_file_spec);
            fprintf(stderr, "%s\n%s\n%s\n%s\n", em0, em1, em2, em3);
            exit(EXIT_FAILURE);
        }
    }
    char ttyname[MAXLEN];
    char cmenu_user[MAXLEN];
    char *p = getenv(_("USER"));
    strnz__cpy(cmenu_user, p, MAXLEN - 1);
    if (ttyname_r(STDERR_FILENO, ttyname, sizeof(ttyname)) == 0)
        if (__G->f_logging && __G->disp_level_mask)
            lf_log(LL_ALL, _("Lf_Log started by user %s, thread %lu, on terminal '%s'"), cmenu_user, thread_id, ttyname);
    return;
}
/**
 * @brief Write a record to the RMET file.
 *
 * This function writes a record containing the object name, address, and size
 * to the RMET file specified in the global context. If the RMET file is not
 * already open, it attempts to open it. If the write operation fails, an error
 * message is printed to standard error.
 *
 * @param __G Pointer to the global context containing RMET file settings.
 * @param obj_name The name of the object being recorded.
 * @param obj_addr The address of the object being recorded.
 * @param obj_size The size of the object being recorded.
 */
void rmet_write(GlobalContext *__G,
                char *obj_name,
                void *obj_addr,
                size_t obj_size) {
    if (__G->rmet_fd == -1)
        __G->rmet_fd = open(__G->rmet_file_spec, O_WRONLY | O_CREAT | O_TRUNC, 0o0644);
    if (__G->rmet_fd == -1) {
        close(__G->rmet_fd);
        perror("Failed to open rmet file");
    }
    char tmp_str[MAXLEN];
    ssnprintf(tmp_str, MAXLEN - 1, "%-35s %p %zu\n",
              obj_name,
              obj_addr,
              obj_size);
    size_t tmp_str_len = strlen(tmp_str);
    if (write(__G->rmet_fd, tmp_str, tmp_str_len) == -1)
        perror("Failed to write atomic rmet record");
    return;
}
void log_write_disp(const LogLevel level, GlobalContext *__G, LogCtx *log_ctx, const char *file,
                    const char *func, const int line, const char *fmt, ...) {
    if (!(level == LL_UNMASKABLE) && !(__G->disp_level_mask & log_level_meta[level].bits))
        return;
    va_list args;
    va_start(args, fmt);
    switch (__G->disp_timestamp_style) {
    case TS_ZULU_TIME:
        iso8601_timestamp(log_ctx, false);
        break;
    case TS_LOCAL_TIME:
        iso8601_timestamp(log_ctx, true);
        break;
    case TS_CODER_TIME:
        coders_timestamp(log_ctx);
        break;
    case TS_COUNT:
        break;
    }
    char log_record[MAX_LOG_REC_LEN];
    ssnprintf(log_record, sizeof(log_record), "%s[%s%-8s%s]<%s:%-12s:%5d> ",
              log_ctx->time_buf, log_level_meta[level].SGR, log_level_meta[level].name, ANSI_RESET,
              file, func, line);
    size_t len = strlen(log_record);
    vssnprintf(log_record + len, sizeof(log_record) - len, fmt, args);
    len = strlen(log_record);
    log_record[len++] = '\n';
    if ((level == LL_UNMASKABLE) || __G->disp_level_mask & log_level_meta[level].bits) {
        if (write(STDERR_FILENO, log_record, len) == -1)
            perror("Failed to write atomic error record");
        va_end(args);
        return;
    }
}

void log_write_file(const LogLevel level, GlobalContext *__G, LogCtx *log_ctx, const char *file,
                    const char *func, const int line, const char *fmt, ...) {
    if (!(level == LL_UNMASKABLE) && !(__G->file_level_mask & log_level_meta[level].bits))
        return;

    va_list args;
    va_start(args, fmt);
    if ((__G->file_level_mask & log_level_meta[level].bits) &&
        (__G->log_fd == -1))
        log_open(__G, log_ctx, log_ctx->thread_id);
    struct statx stx = {0};
    if (__G->log_fd == -1 ||
        ((statx(__G->log_fd, NULL, AT_SYMLINK_NOFOLLOW | AT_STATX_DONT_SYNC, STATX_SIZE, &stx) == 0) &&
         (stx.stx_size >= MAX_LOG_SIZE))) {
        lf_log(LL_INFO, "Log file size exceeded %lld bytes, rotating log file", (long long)MAX_LOG_SIZE);
        if (__G->log_fd != -1) {
            close(__G->log_fd);
            __G->log_fd = -1;
        }
        char old_archive[MAXLEN];
        strnz__cpy(old_archive, __G->log_file_spec, MAXLEN - 1);
        strnz__cat(old_archive, ".closed", MAXLEN - 1);
        rename(__G->log_file_spec, old_archive);
        log_open(__G, log_ctx, log_ctx->thread_id);
    }
    switch (__G->file_timestamp_style) {
    case TS_ZULU_TIME:
        iso8601_timestamp(log_ctx, false);
        break;
    case TS_LOCAL_TIME:
        iso8601_timestamp(log_ctx, true);
        break;
    case TS_CODER_TIME:
        coders_timestamp(log_ctx);
        break;
    case TS_COUNT:
        break;
    }
    char log_record[MAX_LOG_REC_LEN];
    ssnprintf(log_record, sizeof(log_record), "%s[%s%-8s%s]<%s:%-12s:%5d> ",
              log_ctx->time_buf, log_level_meta[level].SGR, log_level_meta[level].name, ANSI_RESET,
              file, func, line);
    size_t len = strlen(log_record);
    vssnprintf(log_record + len, sizeof(log_record) - len, fmt, args);
    len = strlen(log_record);
    log_record[len++] = '\n';
    if (__G->file_level_mask & log_level_meta[level].bits) {
        if (write(__G->log_fd, log_record, len) == -1)
            perror("Failed to write atomic log record");
    }
}
/**
 * @brief Parse a local date-time string into a time_t value.
 *
 * This function attempts to parse a date-time string in various formats
 * (full date-time, time only, or date only) and converts it into a time_t
 * value representing the corresponding local time. If parsing fails,
 * it returns false.
 *
 * @param s The input date-time string to be parsed.
 * @return The corresponding time_t value if parsing is successful; false otherwise.
 */
time_t parse_local_date_time(const char *s) {
    struct tm tmv;
    memset(&tmv, 0, sizeof tmv);
    tmv.tm_isdst = -1;
    if (strptime(s, "%Y-%m-%dT%H:%M:%S", &tmv) == NULL) {
        if (strptime(s, "%H:%M:%S", &tmv) == NULL) {
            if (strptime(s, "%Y-%m-%d", &tmv) == NULL) {
                return false;
            } else {
                tmv.tm_hour = 0;
                tmv.tm_min = 0;
                tmv.tm_sec = 0;
            }
        } else {
            time_t now = time(NULL);
            struct tm now_tm;
            localtime_r(&now, &now_tm);
            tmv.tm_year = now_tm.tm_year;
            tmv.tm_mon = now_tm.tm_mon;
            tmv.tm_mday = now_tm.tm_mday;
        }
    }
    return mktime(&tmv);
}
/**
 * @brief Parse a date-time delta string into a time_t value.
 *
 * This function parses a date-time delta string (e.g., "1y2mo3d4h5m6s") and
 * calculates the corresponding time_t value by subtracting the specified
 * delta from the current local time. It returns the resulting time_t value.
 *
 * @param str The input date-time delta string to be parsed.
 * @return The corresponding time_t value after applying the delta.
 */
time_t parse_date_time_delta(char *arg) {
    struct tm tmv;
    memset(&tmv, 0, sizeof tmv);
    tmv.tm_isdst = -1;
    int y = 0, mo = 0, d = 0, h = 0, m = 0, s = 0;
    parse_time_string(arg, &y, &mo, &d, &h, &m, &s);
    time_t now = time(NULL);
    struct tm now_tm;
    tmv = *localtime_r(&now, &now_tm);
    tmv.tm_year = now_tm.tm_year - y;
    tmv.tm_mday = now_tm.tm_mday - d;
    tmv.tm_hour = now_tm.tm_hour - h;
    tmv.tm_min = now_tm.tm_min - m;
    return mktime(&tmv);
}
/**
 * @brief Parse a time string into its components.
 *
 * This function takes a time string (e.g., "1y2mo3d4h5m6s") and extracts
 * the individual components (years, months, days, hours, minutes, seconds).
 * It uses regular expressions to match and extract the values for each
 * component. The extracted values are stored in the provided output variables.
 *
 * @param time_str The input time string to be parsed.
 * @param years Pointer to an integer where the number of years will be stored.
 * @param months Pointer to an integer where the number of months will be stored.
 * @param days Pointer to an integer where the number of days will be stored.
 * @param hours Pointer to an integer where the number of hours will be stored.
 * @param minutes Pointer to an integer where the number of minutes will be stored.
 * @param seconds Pointer to an integer where the number of seconds will be stored.
 */
void parse_time_string(const char *time_str, int *years, int *months, int *days, int *hours, int *minutes, int *seconds) {
    // Initialize the output variables to 0
    *years = 0;
    *months = 0;
    *days = 0;
    *hours = 0;
    *minutes = 0;
    *seconds = 0;

    // Define the regular expression pattern to match the time components
    const char *pattern = "([0-9]+)y|([0-9]*)mo|([0-9]+)d|([0-9]+)h|([0-9]+)m|([0-9]+s)";

    regex_t regex;
    regmatch_t matches[7]; // We will have up to 6 matches (years , months, days, hours, minutes, seconds)
    // Compile the regular expression
    if (regcomp(&regex, pattern, REG_EXTENDED) != 0) {
        fprintf(stderr, "Could not compile regex\n");
        return;
    }
    // Execute the regular expression on the input string
    const char *p = time_str;
    while (regexec(&regex, p, 6, matches, 0) == 0) {
        // Check which component was matched and extract the value
        // years
        if (matches[1].rm_so != -1) { // Years
            char year_str[10];
            strncpy(year_str, p + matches[1].rm_so, matches[1].rm_eo - matches[1].rm_so);
            year_str[matches[1].rm_eo - matches[1].rm_so] = '\0';
            *years = atoi(year_str);
        }
        // months
        if (matches[2].rm_so != -1) { // Days
            char month_str[10];
            strncpy(month_str, p + matches[2].rm_so, matches[2].rm_eo - matches[2].rm_so);
            month_str[matches[2].rm_eo - matches[2].rm_so] = '\0';
            *months = atoi(month_str);
        }
        // days
        if (matches[3].rm_so != -1) { // Days
            char day_str[10];
            strncpy(day_str, p + matches[3].rm_so, matches[3].rm_eo - matches[3].rm_so);
            day_str[matches[3].rm_eo - matches[3].rm_so] = '\0';
            *days = atoi(day_str);
        }
        // hours
        if (matches[4].rm_so != -1) { // Hours
            char hour_str[10];
            strncpy(hour_str, p + matches[4].rm_so, matches[4].rm_eo - matches[4].rm_so);
            hour_str[matches[4].rm_eo - matches[4].rm_so] = '\0';
            *hours = atoi(hour_str);
        }
        // minutes
        if (matches[5].rm_so != -1) { // Minutes
            char minute_str[10];
            strncpy(minute_str, p + matches[5].rm_so, matches[5].rm_eo - matches[5].rm_so);
            minute_str[matches[5].rm_eo - matches[5].rm_so] = '\0';
            *minutes = atoi(minute_str);
        }
        // seconds
        if (matches[6].rm_so != -1) { // Minutes
            char second_str[10];
            strncpy(second_str, p + matches[6].rm_so, matches[6].rm_eo - matches[6].rm_so);
            second_str[matches[6].rm_eo - matches[6].rm_so] = '\0';
            *seconds = atoi(second_str);
        }
        // Move the pointer forward to continue searching for more matches
        p += matches[0].rm_eo;
    }

    // Free the compiled regular expression
    regfree(&regex);
}
/**
 * @brief Format a time difference into a human-readable string.
 *
 * This function takes a time_t value representing a past timestamp and calculates
 * the difference between the current time and that timestamp. It formats the
 * difference into a human-readable string indicating how long ago the event
 * occurred (e.g., "2y 3mo 5d 4h 30m 20s ago"). The formatted string is stored in
 * the provided buffer.
 *
 * @param t The past timestamp to calculate the difference from.
 * @param buf The buffer where the formatted string will be stored.
 * @param n The size of the buffer `buf`.
 * @return A pointer to the buffer containing the formatted string.
 */
char *format_date_time_delta(time_t t, char *buf, size_t n) {
    time_t now = time(NULL);
    double diff = difftime(now, t);
    struct tm *tm_t = localtime(&t);
    struct tm *tm_now = localtime(&now);
    time_t diff_time = (time_t)diff;
    struct tm *tm_diff = gmtime(&diff_time);
    tm_diff->tm_year -= 70;
    tm_diff->tm_mday -= 1;
    if (tm_diff->tm_year > 0)
        snprintf(buf, n, "%dy %dmo %dd %dh %dm %ds ago", tm_diff->tm_year, tm_diff->tm_mon, tm_diff->tm_mday, tm_diff->tm_hour, tm_diff->tm_min, tm_diff->tm_sec);
    else if (tm_diff->tm_mon > 0)
        snprintf(buf, n, "%dmo %dd %dh %dm %ds ago", tm_diff->tm_mon, tm_diff->tm_mday, tm_diff->tm_hour, tm_diff->tm_min, tm_diff->tm_sec);
    else if (tm_diff->tm_mday > 0)
        snprintf(buf, n, "%dd %dh %dm %ds ago", tm_diff->tm_mday, tm_diff->tm_hour, tm_diff->tm_min, tm_diff->tm_sec);
    else if (tm_diff->tm_hour > 0)
        snprintf(buf, n, "%dh %dm %ds ago", tm_diff->tm_hour, tm_diff->tm_min, tm_diff->tm_sec);
    else if (tm_diff->tm_min > 0)
        snprintf(buf, n, "%dm %ds ago", tm_diff->tm_min, tm_diff->tm_sec);
    else if (tm_diff->tm_sec > 0)
        snprintf(buf, n, "%ds ago", tm_diff->tm_sec);
    return buf;
}

/**
 * @brief Format a local timestamp into a string buffer.
 *
 * This function takes a time_t value representing a local timestamp and formats it
 * into a string representation in the format "YYYY-MM-DDTHH:MM:SS". The formatted
 * string is stored in the provided buffer, which should be large enough to hold
 * the resulting string (at least 20 bytes).
 *
 * @param t The time_t value representing the local timestamp to format.
 * @param buf The buffer where the formatted timestamp will be stored.
 * @param n The size of the buffer `buf`.
 * @return A pointer to the buffer containing the formatted timestamp.
 */
char *format_local_timestamp(time_t t, char *buf, size_t n) {
    struct tm tmv;
    localtime_r(&t, &tmv);
    strftime(buf, n, "%Y-%m-%dT%H:%M:%S", &tmv);
    return buf;
}
/**
 * @brief Expand the tilde (~) in a file path to the user's home directory.
 *
 * This function checks if the input string `str` starts with a tilde followed by a slash ("~/").
 * If it does, it replaces the tilde with the value of the "HOME" environment variable, effectively
 * expanding the path to the user's home directory. The expanded path is copied back into `str`.
 *
 * @param str The input string containing the file path to be expanded.
 * @param path_maxlen The maximum length of the output path buffer.
 * @return true if the expansion was successful, false otherwise (e.g., if `str` is null or empty).
 */
bool expand_tilde(char *str, uint path_maxlen) {
    if (str == nullptr || *str == '\0')
        return false;
    const char tgt[3] = "~/";
    char path[MAXLEN];
    char *e = getenv("HOME");
    strnz__cpy(path, e, MAXLEN - 1);
    strnz__cat(path, "/", MAXLEN - 1);
    char *tmp;
    tmp = rep_substring(str, tgt, path);
    strnz__cpy(str, tmp, path_maxlen - 1);
    free(tmp);
    return true;
}
/**
 * @brief Replace all occurrences of a target substring with a replacement substring in the original string.
 *
 * This function searches for all occurrences of the target substring `tgt_s` in the original string `org_s`
 * and replaces them with the replacement substring `rep_s`. It returns a newly allocated string with the
 * replacements made. If any of the input strings are empty or if the target substring is found within the
 * replacement substring, it returns `nullptr`.
 *
 * @param org_s The original string to search within.
 * @param tgt_s The target substring to be replaced.
 * @param rep_s The replacement substring to replace the target with.
 * @return A newly allocated string with replacements made, or `nullptr` on error.
 */
char *rep_substring(const char *org_s, const char *tgt_s, const char *rep_s) {
    if (*org_s == '\0' || *tgt_s == '\0' || *rep_s == '\0')
        return nullptr;
    if (strstr(org_s, tgt_s) == nullptr)
        return strdup(org_s);
    if (strstr(rep_s, tgt_s) != nullptr)
        return nullptr;
    if (tgt_s == rep_s || tgt_s == org_s || rep_s == org_s)
        return strdup(org_s);
    if (strcmp(org_s, tgt_s) == 0)
        return strdup(rep_s);
    char *out_s, *ip, *tmp;
    uint tgt_l = strlen(tgt_s);
    uint rep_l = strlen(rep_s);
    uint head_l;
    uint n = 0;
    ip = (char *)org_s;
    while ((tmp = strstr(ip, tgt_s)) != nullptr) {
        n++;
        ip = tmp + tgt_l;
    }
    out_s = malloc(strlen(org_s) + (rep_l - tgt_l) * n + 1);
    if (!out_s) {
        return nullptr;
    }
    tmp = out_s;
    ip = (char *)org_s;
    while (n--) {
        char *p = strstr(ip, tgt_s);
        head_l = p - ip;
        strnz__cpy(tmp, ip, head_l);
        tmp += head_l;
        strnz__cpy(tmp, rep_s, MAXLEN - 1);
        tmp += rep_l;
        ip += head_l + tgt_l;
    }
    strnz__cpy(tmp, ip, MAXLEN - 1);
    return out_s;
}
/**
 * @brief A safe wrapper around vsnprintf that handles edge cases and truncation.
 *
 * This function formats a string and writes it to a buffer, ensuring that the
 * output does not exceed the specified buffer size. It handles cases where the
 * buffer is NULL or has zero size, and it returns the number of bytes written.
 *
 * @param buf The buffer to write the formatted string to.
 * @param buf_size The size of the buffer.
 * @param format The format string (printf-style).
 * @param args The variable argument list for formatting.
 * @return The number of bytes written to the buffer, excluding the null terminator.
 */
size_t vssnprintf(char *buf, size_t buf_size, const char *format,
                  va_list args) {
    /* Handle edge cases: an explicit NULL buffer or zero size */
    if (buf == NULL || buf_size == 0)
        return 0;
    int result = vsnprintf(buf, buf_size, format, args);
    if (result < 0) {
        buf[0] = '\0';
        return 0;
    }
    size_t bytes_written = (size_t)result;
    /* Check if the output was truncated due to buffer limits.
     * vsnprintf returns the total bytes *needed*, not bytes written. */
    if (bytes_written >= buf_size)
        return buf_size - 1; // Return the exact length of the truncated string
    return bytes_written;
}
/**
 * @brief A safe wrapper around snprintf that handles edge cases and truncation.
 *
 * This function formats a string and writes it to a buffer, ensuring that the
 * output does not exceed the specified buffer size. It handles cases where the
 * buffer is NULL or has zero size, and it returns the number of bytes written.
 *
 * @param buf The buffer to write the formatted string to.
 * @param buf_size The size of the buffer.
 * @param format The format string (printf-style).
 * @param ... The variable arguments for formatting.
 * @return The number of bytes written to the buffer, excluding the null terminator.
 */
ATTR_FORMAT(printf, 3, 4)
size_t ssnprintf(char *buf, size_t buf_size, const char *format, ...) {
    if (buf == nullptr || format == nullptr || buf_size == 0)
        return 0;
    va_list args;
    size_t result;
    va_start(args, format);
    result = vssnprintf(buf, buf_size, format, args);
    va_end(args);
    return result;
}
/**
 * @brief Check if a given path is a symbolic link that points to a directory.
 *
 * This function uses lstat to check if the specified path is a symbolic link,
 * and then uses stat to check if the target of the symbolic link is a directory.
 *
 * @param path The path to check.
 * @return true if the path is a symbolic link to a directory, false otherwise.
 */
bool is_symlink_to_dir(const char *path) {
    struct statx link_stat = {0};
    struct statx target_stat = {0};
    int flags = AT_SYMLINK_NOFOLLOW | AT_STATX_DONT_SYNC;
    if (statx(AT_FDCWD, path, flags, STATX_TYPE, &link_stat) == 0)
        if (link_stat.stx_mask & STATX_TYPE && S_ISLNK(link_stat.stx_mode))
            if (statx(AT_FDCWD, path, 0, STATX_TYPE, &target_stat) == 0)
                if (target_stat.stx_mask & STATX_TYPE && S_ISDIR(target_stat.stx_mode))
                    return true; // symbolic link to a directory
    return false;
}
/**
 * @brief Convert a string to an unsigned long integer with optional suffixes.
 *
 * This function converts the input string to an unsigned long integer using
 * strtoull. It supports optional suffixes 'G', 'M', and 'K' for gigabytes,
 * megabytes, and kilobytes, respectively. If the conversion fails or if the
 * input string is empty, it returns 0.
 *
 * @param str The input string to convert.
 * @return The converted unsigned long integer value, or 0 if conversion fails.
 */
unsigned long a_to_ul(const char *str) {
    char *endptr;
    unsigned long value = (unsigned long)strtoull(str, &endptr, 10);
    if (endptr == str)
        return 0;
    switch (tolower(*endptr)) {
    case 'g':
        return value * 1024ULL * 1024ULL * 1024ULL;
    case 'm':
        return value * 1024ULL * 1024ULL;
    case 'k':
        return value * 1024ULL;
    default:
        return value;
    }
}
/**
 * @brief Convert a string to an integer with error handling.
 *
 * This function attempts to convert the input string to an integer using
 * strtol. It sets the a_toi_error flag to true if the conversion fails or
 * if the resulting integer is negative. The function returns the converted
 * integer value or -1 in case of an error.
 *
 * @param s The input string to convert.
 * @param a_toi_error Pointer to a boolean flag that indicates if an error occurred.
 * @return The converted integer value, or -1 if an error occurred.
 */
int a_toi(char *s, bool *a_toi_error) {
    if (s == nullptr || *s == '\0') {
        *a_toi_error = true;
        return -1;
    }
    int rc = -1;
    *a_toi_error = false;
    errno = 0;
    if (*s != 0)
        rc = (uint)strtol(s, nullptr, 10);
    if (rc < 0 || errno) {
        rc = -1;
        *a_toi_error = true;
    }
    return rc;
}
/**
 * @brief Copy a string to a destination buffer with a maximum length.
 *
 * This function copies the source string to the destination buffer, ensuring
 * that the total length does not exceed the specified maximum length. It also
 * handles cases where the destination or source is NULL, or when the maximum
 * length is zero.
 *
 * @param d The destination buffer where the source string will be copied.
 * @param s The source string to copy to the destination buffer.
 * @param max_len The maximum length of the destination buffer, including the null terminator.
 * @return The number of characters copied to the destination buffer, excluding the null terminator.
 */
size_t strnz__cpy(char *d, const char *s, size_t max_len) {
    if (d == nullptr || s == nullptr)
        return 0;
    char *e;
    size_t len = 0;
    if (max_len == 0) {
        if (max_len > 0)
            *d = '\0';
        return 0;
    }
    e = d + max_len;
    while (*s != '\0' && *s != '\n' && *s != '\r' && d < e) {
        *d++ = *s++;
        len++;
    }
    *d = '\0';
    return len;
}
/**
 * @brief Concatenate a string to a destination buffer with a maximum length.
 *
 * This function appends the source string to the destination buffer, ensuring
 * that the total length does not exceed the specified maximum length. It also
 * handles cases where the destination or source is NULL, or when the maximum
 * length is zero.
 *
 * @param d The destination buffer to which the source string will be appended.
 * @param s The source string to append to the destination buffer.
 * @param max_len The maximum length of the destination buffer, including the null terminator.
 * @return The total number of characters in the destination buffer after concatenation, excluding the null terminator.
 */
size_t strnz__cat(char *d, const char *s, size_t max_len) {
    if (d == nullptr || s == nullptr)
        return 0;
    if (max_len == 0)
        return 0;
    char *e;
    size_t len = 0;
    e = d + max_len;
    while (*d != '\0' && *d != '\n' && *d != '\r' && d < e) {
        d++;
        len++;
    }
    while (*s != '\0' && *s != '\n' && *s != '\r' && d < e) {
        *d++ = *s++;
        len++;
    }
    *d = '\0';
    return len;
}
/**
 * @brief Check if a given path is a directory.
 *
 * This function uses the stat system call to retrieve information about the
 * specified path and checks if it is a directory. It returns true if the path
 * is a directory, and false otherwise.
 *
 * @param path The path to check.
 * @return true if the path is a directory, false otherwise.
 */
bool is_directory(const char *path) {
    struct statx statbuf = {0};
    int flags = AT_SYMLINK_NOFOLLOW | AT_STATX_DONT_SYNC;
    if (statx(AT_FDCWD, path, flags, STATX_TYPE, &statbuf) == 0)
        if (statbuf.stx_mask & STATX_TYPE && S_ISDIR(statbuf.stx_mode))
            return true;
    return false;
}
/**
 * @brief Validate a regular expression pattern.
 *
 * This function checks if the provided regex pattern is valid by attempting to
 * compile it using the POSIX regex library. It returns true if the compilation
 * is successful, indicating that the pattern is valid, and false otherwise.
 *
 * @param pattern The regex pattern to validate.
 * @return true if the pattern is valid, false otherwise.
 */
bool is_valid_regex(const char *pattern) {
    regex_t regex;
    uint ret = regcomp(&regex, pattern, REG_EXTENDED);
    regfree(&regex);
    if (ret == 0)
        return true;
    return false;
}
/**
 * @brief Parse the LS_COLORS environment variable and populate the DirColors structure.
 *
 * This function initializes the DirColors structure with default color codes and then
 * parses the LS_COLORS environment variable to override these defaults based on user-defined
 * color rules. It supports both simple extension rules and glob patterns, as well as specific
 * file type color codes.
 *
 * @param dc Pointer to the DirColors structure to be populated.
 */
static void parse_ls_colors(DirColors *dc) {
    memset(dc, 0, sizeof(*dc));
    dc->rs = "0";
    dc->di = "01;34";
    dc->ln = "01;36";
    dc->ex = "01;32";

    const char *env = getenv("LS_COLORS");
    if (!env || !*env)
        return;

    dc->raw_buf = strdup(env);
    char *saveptr = NULL;
    for (char *tok = strtok_r(dc->raw_buf, ":", &saveptr); tok; tok = strtok_r(NULL, ":", &saveptr)) {
        char *eq = strchr(tok, '=');
        if (!eq)
            continue;
        *eq = '\0';
        const char *ext = tok;
        const char *code = eq + 1;
        size_t ext_len = strlen(ext);

        if (code[0] == '\0' || strcmp(code, "0") == 0 || strcmp(code, "00") == 0)
            code = nullptr;

        if (is_simple_ext_rule(ext, &ext, &ext_len))
            ext_map_insert(&dc->ext_map, ext, ext_len, code);
        else if (ext[0] == '*' || ext[0] == '.') {
            dc->globs = realloc(dc->globs, (dc->glob_count + 1) * sizeof(ColorRule));

            const char *pat = ext;
            GlobKind kind = GLOB_FNMATCH;
            size_t pat_len = strlen(ext);

            if (ext[0] == '*' && !strpbrk(ext + 1, "*?[")) {
                pat = ext + 1;         // strip leading '*', points to "Makefile"
                pat_len = pat_len - 1; // 8
                kind = GLOB_SUFFIX;    // matches "Makefile", "GNUmakefile", etc.
            } else if (!strpbrk(ext, "*?[")) {
                kind = GLOB_EXACT; // exact match (e.g., ".gitignore" or "Makefile")
            }

            dc->globs[dc->glob_count++] = (ColorRule){
                .pattern = (char *)pat,
                .code = (char *)code,
                .len = pat_len,
                .kind = kind,
            };
        } else if (strcmp(ext, "rs") == 0)
            dc->rs = code;
        else if (strcmp(ext, "fi") == 0)
            dc->fi = code;
        else if (strcmp(ext, "di") == 0)
            dc->di = code;
        else if (strcmp(ext, "ln") == 0) {
            dc->ln = code;
            strcmp(code, "target") == 0 ? (dc->or_code = code) : (dc->or_code = nullptr);
        } else if (strcmp(ext, "or") == 0)
            dc->or_code = code;
        else if (strcmp(ext, "pi") == 0)
            dc->pi = code;
        else if (strcmp(ext, "so") == 0)
            dc->so = code;
        else if (strcmp(ext, "bd") == 0)
            dc->bd = code;
        else if (strcmp(ext, "cd") == 0)
            dc->cd = code;
        else if (strcmp(ext, "ex") == 0)
            dc->ex = code;
        else if (strcmp(ext, "su") == 0)
            dc->su = code;
        else if (strcmp(ext, "sg") == 0)
            dc->sg = code;
        else if (strcmp(ext, "tw") == 0)
            dc->tw = code;
        else if (strcmp(ext, "ow") == 0)
            dc->ow = code;
        else if (strcmp(ext, "st") == 0)
            dc->st = code;
        ext_map_insert(&dc->ext_map, ext, ext_len, code);
    }
}
/**
 * @brief Lookup the color code for a file based on its type and stat information.
 *
 * This function determines the appropriate color code for a file based on its
 * directory entry type (d_type) and, if necessary, its stat information. It
 * first checks if the stat information is already cached to avoid redundant
 * system calls. If not, it uses the d_type for quick lookups of common file
 * types. If the d_type is unknown or requires further inspection, it performs
 * a relative fstatat call to retrieve the stat information and determine the
 * color code.
 *
 * @param dc Pointer to the DirColors structure containing color rules.
 * @param __tl Pointer to the ThreadLocal structure containing cached stat info.
 * @param d_type The directory entry type (DT_* constants).
 * @return A pointer to the color code string corresponding to the file type and permissions.
 */
static const char *lookup_entry_color(const DirColors *dc, ThreadLocal *__tl, unsigned char d_type) {
    // 1. Reuse stat if finder() already fetched it for symlink/cycle checks
    if (__tl->stx_cached)
        return color_from_stat(__tl, dc, true);

    // 2. Zero-syscall fast paths from d_type
    switch (d_type) {
    case DT_REG:
        if (!dc->su && !dc->sg && !dc->ex)
            return lookup_ext_color(__tl, dc, __tl->d_name, __tl->d_name_len);
        break;
    case DT_DIR:
        if (!dc->tw && !dc->ow && !dc->st)
            return dc->di;
        break;
    case DT_LNK:
        if (!dc->or_code)
            return dc->ln;
        break;
    case DT_FIFO:
        return dc->pi;
    case DT_SOCK:
        return dc->so;
    case DT_BLK:
        return dc->bd;
    case DT_CHR:
        return dc->cd;
    default:
        break;
    }
    // 3. Relative fstatat using already-open dir_fd (avoids walking full path
    // from '/')

    if (__tl->dir_fd < 0)
        return dc->fi;
    int stx_flags = AT_SYMLINK_NOFOLLOW | AT_STATX_FORCE_SYNC;
    int stx_mask = STATX_BASIC_STATS | STATX_BTIME;
    if (statx(__tl->dir_fd, __tl->d_name, stx_flags, stx_mask, __tl->stx) == -1)
        return dc->fi;
    __tl->stx_cached = true;
    return color_from_stat(__tl, dc, true);
}
/**
 * @brief Determine the color code for a file based on its stat information.
 *
 * This function checks the file type and permissions in the provided stat
 * structure and returns the corresponding color code from the DirColors
 * structure. It handles various file types, including regular files, directories,
 * symbolic links, and special files, as well as permission bits for suid, sgid,
 * and executable files. It also checks for broken symbolic links if requested.
 *
 * @param dc Pointer to the DirColors structure containing color rules.
 * @param st Pointer to the stat structure containing file information.
 * @param dir_fd The directory file descriptor for relative path lookups.
 * @param name The name of the file (used for extension and glob matching).
 * @param name_len The length of the file name.
 * @param check_broken_link Whether to check for broken symbolic links.
 * @return A pointer to the color code string corresponding to the file type and permissions.
 */
static const char *color_from_stat(ThreadLocal *__tl, const DirColors *dc, bool check_broken_link) {
    if (S_ISLNK(__tl->stx->stx_mode)) {
        if (check_broken_link && dc->or_code && __tl->dir_fd >= 0 && __tl->d_name != nullptr) {
            struct stat target_st;
            if (fstatat(__tl->dir_fd, __tl->d_name, &target_st, 0) != 0)
                return dc->or_code;
        }
        return dc->ln;
    }
    if (S_ISDIR(__tl->stx->stx_mode)) {
        if ((__tl->stx->stx_mode & S_ISVTX) && (__tl->stx->stx_mode & S_IWOTH) && dc->tw)
            return dc->tw;
        if ((__tl->stx->stx_mode & S_IWOTH) && dc->ow)
            return dc->ow;
        if ((__tl->stx->stx_mode & S_ISVTX) && dc->st)
            return dc->st;
        return dc->di;
    }
    if (S_ISFIFO(__tl->stx->stx_mode))
        return dc->pi;
    if (S_ISSOCK(__tl->stx->stx_mode))
        return dc->so;
    if (S_ISBLK(__tl->stx->stx_mode))
        return dc->bd;
    if (S_ISCHR(__tl->stx->stx_mode))
        return dc->cd;
    if (S_ISREG(__tl->stx->stx_mode)) {
        if ((__tl->stx->stx_mode & S_ISUID) && dc->su)
            return dc->su;
        if ((__tl->stx->stx_mode & S_ISGID) && dc->sg)
            return dc->sg;
        if ((__tl->stx->stx_mode & (S_IXUSR | S_IXGRP | S_IXOTH)) && dc->ex)
            return dc->ex;
        if (__tl->d_name != nullptr) {
            const char *code = lookup_ext_color(__tl, dc, __tl->d_name, __tl->d_name_len);
            if (code != nullptr)
                return code;
            // Check compound/special globs first
            // (usually 0-3 items like *.tar.gz or *~)
            for (size_t i = 0; i < dc->glob_count; i++) {
                const ColorRule *r = &dc->globs[i];
                if (r->kind == GLOB_SUFFIX) {
                    if (__tl->d_name_len >= r->len && memcmp(__tl->d_name + __tl->d_name_len - r->len, r->pattern, r->len) == 0)
                        return r->code;
                } else if (r->kind == GLOB_EXACT) {
                    if (__tl->d_name_len == r->len && memcmp(__tl->d_name, r->pattern, r->len) == 0)
                        return r->code;
                } else if (fnmatch(r->pattern, __tl->d_name, 0) == 0) {
                    return r->code;
                }
            }
        }
    }
    return dc->fi;
}
static inline const char *lookup_ext_color(ThreadLocal *__tl, const DirColors *dc, char *name, size_t name_len) {
    const char *code = nullptr;
    char *dot = nullptr;
    size_t len = name_len;
    char *n = name;
    while (1) {
        if (len > 2)
            dot = (char *)memchr(n + 1, '.', len - 1);
        else
            dot = nullptr;
        if (!dot)
            break;
        size_t ext_len = (n + len) - dot;
        code = ext_map_find(&dc->ext_map, dot, ext_len);
        if (code != nullptr)
            return code;
        n = dot;
        len = ext_len;
    }
    for (size_t i = 0; i < dc->glob_count; i++) {
        const ColorRule *r = &dc->globs[i];
        if (r->kind == GLOB_SUFFIX) {
            if (__tl->d_name_len >= r->len && memcmp(__tl->d_name + __tl->d_name_len - r->len, r->pattern, r->len) == 0)
                return r->code;
        } else if (r->kind == GLOB_EXACT) {
            if (__tl->d_name_len == r->len &&
                memcmp(__tl->d_name, r->pattern, r->len) == 0)
                return r->code;
        } else if (fnmatch(r->pattern, __tl->d_name, 0) == 0) {
            return r->code;
        }
    }
    if (!__tl->ext_uppercase) { // if true, we already checked the lowercase version
        // Convert the filename to lowercase for case-insensitive extension matching
        for (size_t i = 0; i < __tl->d_name_len; i++) {
            if (__tl->d_name[i] >= 'A' && __tl->d_name[i] <= 'Z') {
                __tl->tmp_name[i] = __tl->d_name[i] + 32;
                __tl->ext_uppercase = true; // found uppercase letter
            } else
                __tl->tmp_name[i] = __tl->d_name[i];
        }
        __tl->tmp_name[__tl->d_name_len] = '\0';
        if (!__tl->ext_uppercase) // No need to recurse
            return dc->fi;
        n = __tl->tmp_name;
        len = __tl->d_name_len;
        code = lookup_ext_color(__tl, dc, n, len);
        if (code != nullptr)
            return code;
    }
    return dc->fi;
}
/**
 * @brief Compute the FNV-1a hash of a string.
 *
 * This function calculates the FNV-1a hash for the given string `s` of length `len`.
 * The FNV-1a hash is a widely used non-cryptographic hash function known for its
 * simplicity and good distribution properties. It is often used in hash tables
 * and other data structures where fast hashing is required.
 *
 * @param s The input string to hash.
 * @param len The length of the input string.
 * @return The computed FNV-1a hash value as a 32-bit unsigned integer.
 */
static inline uint32_t fnv1a_hash(const char *s, size_t len) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < len; i++) {
        h ^= (unsigned char)s[i];
        h *= 16777619u;
    }
    return h;
}
/**
 * @brief Insert a file extension and its corresponding color code into the extension map.
 *
 * This function adds a new entry to the extension map, associating a file extension
 * with a specific color code. It uses the FNV-1a hash function to determine the
 * appropriate index in the hash table and handles collisions using linear probing.
 * If the color code is null or represents no color, the entry is not added.
 *
 * @param map Pointer to the ExtColorMap structure where the entry will be inserted.
 * @param ext The file extension to be associated with a color code (e.g., ".txt").
 * @param ext_len The length of the file extension string.
 * @param code The color code string to associate with the file extension (e.g., "01;34").
 */
static void ext_map_insert(ExtColorMap *map, const char *ext, size_t ext_len, const char *code) {
    uint32_t hash = 0;
    union Ext {
        uint64_t inline_ext;
        char inline_str[8];
    } e;
    if (!code || !*code || strcmp(code, "0") == 0 || strcmp(code, "00") == 0)
        return;
    hash = fnv1a_hash(ext, ext_len) & (EXT_MAP_CAP - 1);
    memcpy(e.inline_str, ext, min(ext_len, 8));
    for (size_t i = 0; i < EXT_MAP_CAP; i++) {
        ExtSlot *slot = &map->slots[(hash + i) & (EXT_MAP_CAP - 1)];
        if (slot->ext == nullptr) {
            slot->ext = ext;
            slot->ext_len = ext_len;
            slot->code = code;
            slot->hash = hash;
            memcpy(&slot->inline_str, ext, min(ext_len, 8));
            return;
        }
        if (slot->ext_len == ext_len &&
            memcmp(slot->ext, ext, ext_len) == 0)
            return;
    }
}
/**
 * @brief Find the color code associated with a file extension in the extension map.
 *
 * This function searches for a given file extension in the extension map and returns
 * the corresponding color code if found. It uses the FNV-1a hash function to compute
 * the index in the hash table and handles collisions using linear probing. If the
 * extension is not found, it returns nullptr.
 *
 * @param map Pointer to the ExtColorMap structure to search in.
 * @param ext The file extension to look up (e.g., ".txt").
 * @param ext_len The length of the file extension string.
 * @return A pointer to the color code string associated with the file extension, or nullptr if not found.
 */
static inline const char *ext_map_find(const ExtColorMap *map, char *ext, size_t ext_len) {
    if (!ext)
        return nullptr;
    uint32_t idx = 0;
    union Ext {
        uint64_t inline_ext;
        char inline_str[8];
    } e;
    idx = fnv1a_hash(ext, ext_len) & (EXT_MAP_CAP - 1);
    memcpy(e.inline_str, ext, min(ext_len, 8));
    const ExtSlot *slot;
    for (size_t i = 0; i < EXT_MAP_CAP; i++) {
        slot = map->slots + ((idx + i) & (EXT_MAP_CAP - 1));
        if (slot->ext == nullptr)
            return nullptr;
        if (ext_len == slot->ext_len) {
            if (memcmp(slot->ext, ext, ext_len) == 0)
                return slot->code;
        }
    }
    return nullptr;
}
/**
 * @brief Check if a key represents a simple extension rule and extract the extension.
 *
 * This function checks if the provided key string represents a simple file extension rule (e.g., "*.ext" or ".ext"). If it does, it extracts the extension and its length, returning true. If the key does not represent a simple extension rule, it returns false.
 *
 * @param key The input key string to check (e.g., "*.txt" or ".jpg").
 * @param out_ext Pointer to a const char* where the extracted extension will be stored.
 * @param out_len Pointer to a size_t where the length of the extracted extension will be stored.
 * @return true if the key represents a simple extension rule, false otherwise.
 */
static inline bool is_simple_ext_rule(const char *key, const char **out_ext, size_t *out_len) {
    const char *p = nullptr;
    if (key[0] == '*' && key[1] == '.')
        p = key + 1; // points to ".ext"
    else if (key[0] == '.')
        p = key; // points to ".ext"
    else
        return false;

    size_t len = strlen(p);
    if (len < 2)
        return false;
    // Reject wildcards or compound extensions (e.g., ".tar.gz" stays in globs
    // so it wins over ".gz")
    for (size_t i = 1; i < len; i++) {
        if (p[i] == '*' || p[i] == '?' || p[i] == '[' || p[i] == '.')
            return false;
    }
    *out_ext = p;
    *out_len = len;
    return true;
}
/**
 * @brief Determine the file event type based on a string argument.
 *
 * This function checks the last character of the input string `arg` to determine the corresponding file event type. It modifies the input string by removing the last character if it matches one of the recognized event types ('B', 'A', 'C', 'M'). The function returns the appropriate FileEvent enumeration value based on the detected event type.
 *
 * @param arg The input string representing a file event type (e.g., "file.txtB").
 * @return The corresponding FileEvent enumeration value (FE_BIRTH, FE_ACCESS, FE_CHANGE, FE_MODIFY).
 */
FileEvent get_file_event(char *arg) {
    size_t len = strlen(arg);
    int event = FE_MODIFY;
    if (len > 0 && arg[len - 1] == 'B') {
        arg[len - 1] = '\0';
        return FE_BIRTH;
    } else if (len > 0 && arg[len - 1] == 'A') {
        arg[len - 1] = '\0';
        return FE_ACCESS;
    } else if (len > 0 && arg[len - 1] == 'C') {
        arg[len - 1] = '\0';
        return FE_CHANGE;
    } else if (len > 0 && arg[len - 1] == 'M') {
        arg[len - 1] = '\0';
        return FE_MODIFY;
    }
    return FE_MODIFY;
}
/**
 * @brief Check if a string contains any character from a given set of delimiters.
 *
 * This function iterates through the characters of the input string `arg` and checks if any of them match any character in the `delim` string. If a match is found, it returns the matching character. If no matches are found, it returns the null terminator character.
 *
 * @param arg The input string to check for delimiter characters.
 * @param delim The string containing delimiter characters to search for.
 * @return The first matching delimiter character found in `arg`, or '\0' if no matches are found.
 */
int string_contains(char *arg, char *delim) {
    char *s = arg;
    char *d;
    while (*s) {
        d = delim;
        while (*d)
            if (*s == *d++)
                return *s;
        s++;
    }
    return *s;
}
/**
 * @brief Push a new directory frame onto the stack for recursive directory traversal.
 *
 * This function allocates and initializes a new DirFrame structure representing a directory to be traversed. It opens the directory using openat, duplicates the file descriptor, and creates a DIR* stream for reading directory entries. The new frame is then pushed onto the stack, resizing the stack if necessary.
 *
 * @param stack Pointer to the array of DirFrame structures representing the stack.
 * @param len Pointer to the current length of the stack (number of frames).
 * @param cap Pointer to the current capacity of the stack (allocated size).
 * @param parent_fd The file descriptor of the parent directory.
 * @param name The name of the directory to be pushed onto the stack.
 * @return true if the frame was successfully pushed onto the stack, false on failure (e.g., memory allocation or directory opening error).
 */
static bool push_frame(DirFrame **stack, size_t *len, size_t *cap, int parent_fd, const char *name) {
    if (*len == *cap) {
        size_t new_cap = (*cap == 0) ? 32 : (*cap * 2);
        DirFrame *tmp = realloc(*stack, new_cap * sizeof(**stack));
        if (!tmp) {
            return false;
        }
        *stack = tmp;
        *cap = new_cap;
    }
    char *name_copy = strdup(name);
    if (!name_copy) {
        return false;
    }
    int dir_fd = openat(parent_fd, name,
                        O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (dir_fd < 0) {
        free(name_copy);
        return false;
    }
    int dup_fd = fcntl(dir_fd, F_DUPFD_CLOEXEC, 0);
    if (dup_fd < 0) {
        close(dir_fd);
        free(name_copy);
        return false;
    }
    DIR *dir = fdopendir(dup_fd);
    if (!dir) {
        close(dup_fd);
        close(dir_fd);
        free(name_copy);
        return false;
    }
    (*stack)[(*len)++] = (DirFrame){
        .parent_fd = parent_fd,
        .dir_fd = dir_fd,
        .dir = dir,
        .name = name_copy,
    };
    return true;
}
/**
 * @brief Pop a directory frame from the stack and clean up its resources.
 *
 * This function closes the directory stream and file descriptor associated with the top frame of the stack, frees the memory allocated for the directory name, and effectively removes the frame from the stack.
 *
 * @param frame Pointer to the DirFrame structure representing the top frame of the stack to be popped and cleaned up.
 */
static void pop_and_cleanup_frame(DirFrame *frame) {
    closedir(frame->dir); // Also closes dup_fd
    close(frame->dir_fd);
    free(frame->name);
}
/**
 * @brief Recursively remove a directory and its contents in a stack-safe manner.
 *
 * This function attempts to remove the specified directory and all of its contents,
 * including files, subdirectories, and symbolic links. It uses a stack-based approach
 * to avoid deep recursion and potential stack overflow issues. The function handles
 * various file types and errors, ensuring that directories are emptied before removal.
 *
 * @param parent_fd The file descriptor of the parent directory containing the target directory.
 * @param name The name of the directory to be removed.
 * @return 0 on success, -1 on failure (with errno set appropriately).
 */
int rmrf_stack_safe(int parent_fd, const char *name) {
    // Fast path: if target is a file, FIFO, socket, or symlink, unlink immediately
    if (unlinkat(parent_fd, name, 0) == 0) {
        return 0;
    }
    if (errno != EISDIR && errno != EPERM) {
        return -1;
    }
    DirFrame *stack = nullptr;
    size_t len = 0;
    size_t cap = 0;
    int status = 0;
    if (!push_frame(&stack, &len, &cap, parent_fd, name)) {
        return -1;
    }
    while (len > 0) {
        DirFrame *top = &stack[len - 1];
        errno = 0;
        struct dirent *ent = readdir(top->dir);
        if (!ent) {
            if (errno != 0) {
                status = -1;
                break;
            }
            // Directory is now empty: unlink it from its parent and pop
            int pfd = top->parent_fd;
            char *dname = top->name;
            top->name = nullptr; // Transfer ownership so pop doesn't free before unlinkat
            pop_and_cleanup_frame(top);
            len--;
            if (unlinkat(pfd, dname, AT_REMOVEDIR) != 0) {
                free(dname);
                status = -1;
                break;
            }
            free(dname);
            continue;
        }
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }
        // Attempt non-directory unlink first (handles files & symlinks
        // atomically)
        if (unlinkat(top->dir_fd, ent->d_name, 0) == 0) {
            continue;
        }
        if (errno != EISDIR && errno != EPERM) {
            status = -1;
            break;
        }
        // Descend by pushing the subdirectory onto the stack
        if (!push_frame(&stack, &len, &cap, top->dir_fd, ent->d_name)) {
            // Handle race where directory was swapped for a file/symlink before openat
            if (errno == ENOTDIR || errno == ELOOP) {
                if (unlinkat(top->dir_fd, ent->d_name, 0) == 0) {
                    continue;
                }
            }
            status = -1;
            break;
        }
    }
    // Unwind any remaining frames if an error aborted the loop early
    while (len > 0) {
        pop_and_cleanup_frame(&stack[--len]);
    }
    free(stack);
    return status;
}
