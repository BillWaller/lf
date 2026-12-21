/*  timer.c
    high resolution timer as replacement for /bin/time
    Copyright © Bill Waller 2025, 2026
    MIT License
    billxwaller@gmail.com
    7t5v3xbwlf
 */

// replacement for /bin/time
// /bin/time shows time in minutes, seconds, and centiseconds
// timer currently shows time in seconds and milliseconds,
// but may add variable precision and other information as needed
// also shows number of voluntary and involuntary context switches

#define _GNU_SOURCE

#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAXARGS 32
#define MAXLEN 256

static double timespec_diff_sec(struct timespec start, struct timespec end) {
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) / 1e9;
}
static double timeval_to_sec(struct timeval tv) {
    return (double)tv.tv_sec + (double)tv.tv_usec / 1e6;
}

int str_to_args(char **argv, char *arg_str, unsigned int max_args);

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("Usage: %s <command> [args...]\n", argv[0]);
        return 1;
    }
    char *eargstr = argv[1];
    char *eargv[MAXARGS];
    struct timespec start, end;
    FILE *out_fp = stdout;
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        printf("Usage: %s [-o output_file] <command>\n", argv[0]);
        printf("Run a command and measure its execution time and resource usage.\n");
        printf("Options:\n");
        printf("  -o output_file   Write the output to the specified file instead of stdout.\n");
        printf("  --help           Show this help message and exit.\n\n");
        printf("  real - elapsed (wall clock)                     \n");
        printf("  user - time spent executing user instructions   \n");
        printf("   sys - time spent executing kernel instructions \n");
        printf("   cpu - sum of run time for all cpus             \n");
        printf("maxrss - maximum memory resident set size         \n");
        printf("minflt - minor faults                             \n");
        printf("majflt - major faults                             \n");
        printf(" nvcsw - number of voluntary context switches     \n");
        printf("nivcsw - number of involuntary context switches   \n");
        return 0;
    }
    if (argc == 1) {
        fprintf(stderr, "Usage: %s <command> [-o output_file]\n", argv[0]);
        return 1;
    }
    if (argc > 2 && strcmp(argv[1], "-o") == 0) {
        out_fp = fopen(argv[2], "w");
        if (out_fp == NULL) {
            perror("fopen");
            return 1;
        }
        optind = 3;
    } else {
        out_fp = stdout;
        optind = 1;
    }
    int eargc = 0;
    for (int i = optind; i < argc; i++) {
        if (argv[i][0] == '>' || argv[i][0] == '<' || argv[i][0] == '|')
            break;
        eargv[eargc++] = argv[i];
    }
    eargv[argc - optind] = NULL;

    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
        perror("clock_gettime");
        return 1;
    }
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }
    if (pid == 0) {
        execvp(eargv[0], eargv);
        perror("execvp");
        _exit(errno == ENOENT ? 127 : 126);
    }
    signal(SIGINT, SIG_IGN);
    signal(SIGQUIT, SIG_IGN);

    int status;
    struct rusage ru;
    if (wait4(pid, &status, 0, &ru) == -1) {
        perror("wait4");
        return EXIT_FAILURE;
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    double real = timespec_diff_sec(start, end);
    double user = timeval_to_sec(ru.ru_utime);
    double sys = timeval_to_sec(ru.ru_stime);
    double cpu = (real > 0.0) ? ((user + sys) / real) * 100.0 : 0.0;
    fprintf(out_fp, "real %3.3fs, user %3.3fs, sys  %3.3fs, cpu %.1f%%\n", real, user, sys, cpu);
    fprintf(out_fp, "maxrss %ld KB, minflt %ld, majflt %ld", ru.ru_maxrss, ru.ru_minflt, ru.ru_majflt);
    fprintf(out_fp, ", nvcsw %ld, nivcsw %ld\n", ru.ru_nvcsw, ru.ru_nivcsw);
    fclose(out_fp);
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }
    return EXIT_FAILURE;
}
int str_to_args(char **argv, char *arg_str, unsigned int max_args) {
    if (argv == nullptr || arg_str == nullptr || max_args == 0)
        return 0;
    if (*arg_str == '\0')
        return 0;
    uint argc = 0;
    char *p = arg_str;
    char tmp_str[MAXLEN];
    uint in_quotes = 0;
    char *d = tmp_str;

    while (*p != '\0' && argc < max_args) {
        while (isspace((unsigned char)*p))
            p++;
        if (*p == '\0')
            break;
        if (*p == '"') {
            in_quotes = 1;
            p++;
        }
        while (*p != '\0') {
            if (in_quotes) {
                if (*p == '\\' && *(p + 1) == '"') {
                    *d++ = '"';
                    p += 2;
                } else if (*p == '"') {
                    *d++ = '\0';
                    p++;
                    in_quotes = 0;
                    break;
                } else
                    *d++ = *p++;
            } else {
                if (isspace((unsigned char)*p)) {
                    *d++ = '\0';
                    p++;
                    break;
                } else
                    *d++ = *p++;
            }
        }
        *d = '\0';
        d = tmp_str;
        argv[argc++] = strdup(tmp_str);
    }
    argv[argc] = nullptr;
    return argc;
}
