/*  lf2.h
    lf header file
    lf - A lightning fast, lock-free, multi-threaded file finder for linux
    Copyright © Bill Waller 2025, 2026
    MIT License
    billxwaller@gmail.com
    7t5v3xbwlf
 */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif

#define LF_VERSION_MAJOR 0
#define LF_VERSION_MINOR 3
#define LF_VERSION_PATCH 3
#define LF_VERSION "v0.3.3"

#include <argp.h>
#include <fnmatch.h>
#include <pthread.h>
#include <regex.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include <wait.h>

// #define DEBUGT 1
// #define DEBUGF 1
// #define DEBUGX 1
// #define DEBUGY 1
// #define DEBUGZ 1

#if __STDC_VERSION__ < 202311L
#define nullptr NULL
#endif

#define MAX_ARGS 64 /**< maximum number of arguments for external commands */
#define MAXLEN 256  /**< maximum length for various strings and buffers */
// #define MAX_PATH_LEN _POSIX_PATH_MAX
#define MAX_THREADS 64
#define MAX_DEPTH 64
#define STAGE_NODES 32
#define MAX_PATH_LEN PATH_MAX
#define MAX_LOG_RECORD_LEN MAX_PATH_LEN
#define DIR_BUF_SIZE (1 << 17)
#define QUEUE_NODES (1 << 17)
#define INVALID_NODE UINT32_MAX
#define MAX_LOG_REC_LEN 1024
#define MAX_LOG_SIZE (1 << 17)
#define QUEUE_MASK (QUEUE_NODES - 1)
#define OUTPUT_BUF_SIZE (1 << 17)
// #define DEBUG_CHILD_STAGING

#if defined(__has_c_attribute)
#if __has_c_attribute(gnu::format)
#define ATTR_FORMAT(archetype, fmt_idx, first_arg) \
    [[gnu::format(archetype, fmt_idx, first_arg)]]
#endif
#endif
// Fallback for older compilers (C11, C99, etc.) using legacy GCC syntax
#ifndef ATTR_FORMAT
#if defined(__GNUC__) || defined(__clang__)
#define ATTR_FORMAT(archetype, fmt_idx, first_arg) \
    __attribute__((format(archetype, fmt_idx, first_arg)))
#else
#define ATTR_FORMAT(archetype, fmt_idx, \
                    first_arg) /* Unsupported compiler, strip attribute */
#endif
#endif
// Don't set __USE_GNU_GETTEXT as the translations are not yet complete
#ifdef __USE_GNU_GETTEXT
#include <libintl.h>
#define _(String) gettext(String)
#define gettext_noop(String) String
#define N_(String) gettext_noop(String)
#else
#define _(String) (String)
#define N_(String) String
#define textdomain(Domain)
#define bindtextdomain(Package, Directory)
#endif
/*╭──────────────────────────────────────────────────────────────╮
  │ MACROS                                                       │
  ╰──────────────────────────────────────────────────────────────╯*/
#define likely(x) __builtin_expect(!!(x), 1)
#define unlikely(x) __builtin_expect(!!(x), 0)
#define UNUSED(x) (void)(x)
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))
#define ALIGN_UP(size, alignment) (((size) + (alignment) - 1) & ~((alignment) - 1))
#define ALIGN_DOWN(size, alignment) ((size) & ~((alignment) - 1))
#define IS_POWER_OF_TWO(x) (((x) != 0) && (((x) & ((x) - 1)) == 0))
#define ROUND_UP_TO_POWER_OF_TWO(x, power_of_two) \
    (((x) + (power_of_two) - 1) & ~((power_of_two) - 1))
#define ROUND_DOWN_TO_POWER_OF_TWO(x, power_of_two) ((x) & ~((power_of_two) - 1))
#define IS_ALIGNED(ptr, alignment) (((uintptr_t)(const void *)(ptr)) % (alignment) == 0)
#define ALIGN_PTR(ptr, alignment) ((void *)ALIGN_UP((uintptr_t)(ptr), (alignment)))
#define ALIGN_PTR_DOWN(ptr, alignment) ((void *)ALIGN_DOWN((uintptr_t)(ptr), (alignment)))
#define IS_ALIGNED_TO_POWER_OF_TWO(ptr, power_of_two) \
    (((uintptr_t)(const void *)(ptr)) % (power_of_two) == 0)
#define ALIGN_PTR_TO_POWER_OF_TWO(ptr, power_of_two) \
    ((void *)ROUND_UP_TO_POWER_OF_TWO((uintptr_t)(ptr), (power_of_two)))
#define ALIGN_PTR_DOWN_TO_POWER_OF_TWO(ptr, power_of_two) \
    ((void *)ROUND_DOWN_TO_POWER_OF_TWO((uintptr_t)(ptr), (power_of_two)))
#define IS_ALIGNED_TO_64(ptr) IS_ALIGNED_TO_POWER_OF_TWO(ptr, 64)
#define ALIGN_PTR_TO_64(ptr) ALIGN_PTR_TO_POWER_OF_TWO(ptr, 64)
#define ALIGN_PTR_DOWN_TO_64(ptr) ALIGN_PTR_DOWN_TO_POWER_OF_TWO(ptr, 64)
#define IS_ALIGNED_TO_128(ptr) IS_ALIGNED_TO_POWER_OF_TWO(ptr, 128)
#define ALIGN_PTR_TO_128(ptr) ALIGN_PTR_TO_POWER_OF_TWO(ptr, 128)
#define ALIGN_PTR_DOWN_TO_128(ptr) ALIGN_PTR_DOWN_TO_POWER_OF_TWO(ptr, 128)
#define IS_ALIGNED_TO_256(ptr) IS_ALIGNED_TO_POWER_OF_TWO(ptr, 256)
#define ALIGN_PTR_TO_256(ptr) ALIGN_PTR_TO_POWER_OF_TWO(ptr, 256)
#define ALIGN_PTR_DOWN_TO_256(ptr) ALIGN_PTR_DOWN_TO_POWER_OF_TWO(ptr, 256)
#define IS_ALIGNED_TO_512(ptr) IS_ALIGNED_TO_POWER_OF_TWO(ptr, 512)
#define ALIGN_PTR_TO_512(ptr) ALIGN_PTR_TO_POWER_OF_TWO(ptr, 512)
#define ALIGN_PTR_DOWN_TO_512(ptr) ALIGN_PTR_DOWN_TO_POWER_OF_TWO(ptr, 512)
#define IS_ALIGNED_TO_1024(ptr) IS_ALIGNED_TO_POWER_OF_TWO(ptr, 1024)
#define ALIGN_PTR_TO_1024(ptr) ALIGN_PTR_TO_POWER_OF_TWO(ptr, 1024)
#define BLACK(str) "\033[30m" str "\033[0m"
#define RED(str) "\033[31m" str "\033[0m"
#define GREEN(str) "\033[32m" str "\033[0m"
#define YELLOW(str) "\033[33m" str "\033[0m"
#define BLUE(str) "\033[34m" str "\033[0m"
#define MAGENTA(str) "\033[35m" str "\033[0m"
#define CYAN(str) "\033[36m" str "\033[0m"
#define WHITE(str) "\033[37m" str "\033[0m"
#define ORANGE(str) "\033[38;5;208m" str "\033[0m"
#define BBLACK(str) "\033[90m" str "\033[0m"
#define BRED(str) "\033[91m" str "\033[0m"
#define BGREEN(str) "\033[92m" str "\033[0m"
#define BYELLOW(str) "\033[93m" str "\033[0m"
#define BBLUE(str) "\033[94m" str "\033[0m"
#define BCYAN(str) "\033[96m" str "\033[0m"
#define BMAGENTA(str) "\033[95m" str "\033[0m"
#define BWHITE(str) "\033[97m" str "\033[0m"
#define BOLD(str) "\033[1m" str "\033[0m"
#define UNDERLINE(str) "\033[4m" str "\033[0m"
#define REVERSE(str) "\033[7m" str "\033[0m"
#define RESET(str) "\033[0m" str "\033[0m"
#define CLEAR_SCREEN "\033[2J\033[H"

/*╭──────────────────────────────────────────────────────────────╮
  │ LOGGING                                                      │
  ╰──────────────────────────────────────────────────────────────╯*/
#define ANSI_RESET "\033[0m"
#define AS_STRINGS(NAME) #NAME,
#define AS_ENUM(NAME) NAME,
#define LOG_LEVEL_LIST(X) \
    X(NONE)               \
    X(CONFIG)             \
    X(INFO)               \
    X(ERROR)              \
    X(DEBUG)              \
    X(CYCLE)              \
    X(BADLINK)            \
    X(ENQUEUE)            \
    X(DEQUEUE)            \
    X(ALL)                \
    X(THREADS)            \
    X(COUNT_ERRORS)       \
    X(ONLY_ERRORS)        \
    X(SPIN_COUNT)         \
    X(STAGING)            \
    X(UNMASKABLE)
typedef enum : uint16_t { LOG_LEVEL_LIST(AS_ENUM) LOG_LEVEL_COUNT } ll_e;
typedef struct {
    char key;
    const char *name;
    uint16_t bits;
    char SGR[64];
} log_level;
typedef uint16_t LogLevel;
#define TIMESTAMP_STYLE(X) \
    X(LOCAL_TIME)          \
    X(ZULU_TIME)           \
    X(CODER_TIME)
typedef enum {
    TIMESTAMP_STYLE(AS_ENUM) TIMESTAMP_STYLE_COUNT
} __attribute((packed)) tss_e;
#define ANSI_COLOR_LIST(X) \
    X(BLACK)               \
    X(RED)                 \
    X(GREEN)               \
    X(YELLOW)              \
    X(BLUE)                \
    X(CYAN)                \
    X(MAGENTA)             \
    X(WHITE)               \
    X(BBLACK)              \
    X(BRED)                \
    X(BGREEN)              \
    X(BYELLOW)             \
    X(BBLUE)               \
    X(BCYAN)               \
    X(BMAGENTA)            \
    X(BWHITE)              \
    X(ORANGE)              \
    X(BORANGE)             \
    X(RESET)
typedef enum {
    ANSI_COLOR_LIST(AS_ENUM) ANSI_COLOR_COUNT
} __attribute((packed)) sgr_t;
#define MAX_TIMESTAMP_LEN 64
typedef struct {
    long start_nsec;
    long start_sec;
    long p_int_nsec;
    long p_int_sec;
    size_t thread_id;
    char time_buf[MAX_TIMESTAMP_LEN];
    char record[MAX_LOG_REC_LEN];
} LogCtx;
enum {
    OT_NOT_DETERMINED,
    OT_TERMINAL,
    OT_REG,
    OT_PIPE,
    OT_SOCK,
} OutputType;
// HELPER MACROS
#define max(a, b)               \
    ({                          \
        __typeof__(a) _a = (a); \
        __typeof__(a) _b = (b); \
        _a > _b ? _a : _b;      \
    })
#define min(x, y)           \
    ({                      \
        typeof(x) _x = (x); \
        typeof(x) _y = (y); \
        (void)(&_x == &_y); \
        _x < _y ? _x : _y;  \
    })
#define MAX(a, b)           \
    ({                      \
        typeof(a) _a = (a); \
        typeof(y) _b = (b); \
        _a > _b ? _a : _b;  \
    })
#define MIN(x, y)           \
    ({                      \
        typeof(x) _x = (x); \
        typeof(y) _y = (y); \
        (void)(&_x == &_y); \
        _x < _y ? _x : _y;  \
    })
#define ABS(x)                  \
    ({                          \
        __typeof__(x) _a = (x); \
        _a < 0 ? -_a : _a;      \
    })
#define S_TOLOWER(c)                                            \
    ({                                                          \
        int __c = (c);                                          \
        (__c >= 'A' && __c <= 'Z') ? (__c + ('a' - 'A')) : __c; \
    })
#define S_TOUPPER(c)                                            \
    ({                                                          \
        int __c = (c);                                          \
        (__c >= 'a' && __c <= 'z') ? (__c - ('a' - 'A')) : __c; \
    })
#define to_uppercase(c)       \
    if (c >= 'a' && c <= 'z') \
    c -= ' '
#define to_lowercase(c)       \
    if (c >= 'A' && c <= 'Z') \
    c += ' '

/*╭──────────────────────────────────────────────────────────────╮
  │ DIRECTORY DATA                                               │
  ╰──────────────────────────────────────────────────────────────╯*/
struct linux_dirent64 {
    unsigned long long d_ino; /* 64-bit inode number */
    long long d_off;          /* 64-bit offset to next structure */
    unsigned short d_reclen;  /* Size of this dirent */
    unsigned char d_type;     /* File type */
    char d_name[];            /* Filename (null-terminated) */
};
typedef enum {
    LF_HIDE = 0b00000001,      /**< 1 Don't list hidden files */
    LF_ICASE = 0b00000010,     /**< 2 Ignore case in search */
    LF_EXC_REGEX = 0b00000100, /**< 4 Exclude files matching regex */
    LF_REGEX = 0b00001000,     /**< 8 Include files matching regex */
    LF_EXEC = 0b00010000,      /**< 16 Execute command each file */
    LF_USER = 0b00100000,      /**< 32 Select User Name */
    LF_IXUSR = 0b00000001,     /**< 1 Select Files with Execute Permission */
    LF_IWUSR = 0b00000010,     /**< 2 Select Files with Write Permission */
    LF_IRUSR = 0b00000100,     /**< 4 Select Files with Read Permission */
    LF_ISGID = 0b00010000,     /**< 16 Select Setgid Files */
    LF_ISUID = 0b00100000,     /**< 32 Select Setuid Files */
} LFFlags;
typedef enum {
    LF_FIFO = 0b00000001,   /**<   1 named pipe */
    LF_CHR = 0b00000010,    /**<   2 character device */
    LF_DIR = 0b00000100,    /**<   4 directory */
    LF_BLK = 0b00001000,    /**<   8 block */
    LF_REG = 0b00010000,    /**<  16 regular file */
    LF_LNK = 0b00100000,    /**<  32 link */
    LF_SOCK = 0b01000000,   /**<  64 socket */
    LF_UNKNOWN = 0b10000000 /**< 128 unknown */
} LFTypes;
typedef enum {
    F_F0,      // 0
    F_FIFO,    // 1
    F_CHR,     // 2
    F_F1,      // 3
    F_DIR,     // 4
    F_F2,      // 5
    F_BLK,     // 6
    F_F3,      // 7
    F_REG,     // 8
    F_F4,      // 9
    F_LNK,     // 10
    F_F5,      // 11
    F_SOCK,    // 12
    F_F6,      // 13
    F_UNKNOWN, // 14
} F_Type;
enum symlink_mode {
    SYM_P,
    SYM_H,
    SYM_L
};
/*
    dirent d_type to lf_type reference
    ------------------------   --------------------
    d_type      binary   dec   lf_type     binary   dec ordinal
    ---------   -------- ---   ----------- -------- --- -------
    DT_FIFO:    00000001   1   LF_FIFO:    00000001   1     1
    DT_CHR:     00000010   2   LF_CHR:     00000010   2     2
    DT_DIR:     00000100   4   LF_DIR:     00000100   4     3
    DT_BLK:     00000110   6   LF_BLK:     00001000   8     4
    DT_REG:     00001000   8   LF_REG:     00010000  16     5
    DT_LNK:     00001010  10   LF_LNK:     00100000  32     6
    DT_SOCK:    00001100  12   LF_SOCK:    01000000  64     7
    DT_UNKNOWN: 00001110  14   LF_UNKNOWN: 10000000 128     8
*/
#define F_NO_STDERR 1
/*
                      Include     Exclude
                     ----------  ----------
    LF_FIFO       1  0 00000001  7 11111110 named pipe
    LF_CHR        2  1 00000010  6 11111101 character device
    LF_DIR        4  2 00000100  5 11111011 directory
    LF_BLK        8  3 00001000  4 11110111 block device
    LF_REG       16  4 00010000  3 11101111 regular file
    LF_LNK       32  5 00100000  2 11011111 link
    LF_SOCK      64  6 01000000  1 10111111 socket
    LF_UNKNOWN  128  7 10000000  0 01111111 unknown
*/

#define DEFAULTSHELL "/bin/bash"
#define S_WCOK 0x1000  /**< write or create permitted */
#define S_QUIET 0x2000 /**< quiet mode flag for file validation */
#define __atexit                                             \
    {                                                        \
        int rc;                                              \
        rc = atexit(end_pgm);                                \
        if (rc != 0) {                                       \
            fprintf(stderr, "\nCannot set exit function\n"); \
            exit(EXIT_FAILURE);                              \
        }                                                    \
    }

/*╭──────────────────────────────────────────────────────────────╮
  │ QUEUE STRUCTURES                                             │
  ╰──────────────────────────────────────────────────────────────╯*/
#define NO_PARENT UINT32_MAX
/**
 * @brief QueueNode structure for representing a directory node in the queue.
 *
 * This structure is used to represent a directory node in the queue. It contains
 * information about the directory, including its parent index, depth, device ID,
 * inode number, name, and other relevant details. The structure is aligned to 64 bytes
 * for efficient memory access.
 */
typedef struct {
    /**
     * @brief The next free index in the queue.
     *
     * This atomic variable represents the next free index in the queue. It is used
     * to manage the allocation of directory nodes in a thread-safe manner. The
     * variable is aligned to 64 bytes for efficient memory access.
     */
    alignas(64) _Atomic uint32_t next_free; //   8
    /**
     * @brief The number of remaining child directories.
     *
     * This atomic variable represents the number of remaining child directories
     * for the current directory node. It is used to track the progress of directory
     * traversal and processing. The variable is aligned to 64 bytes for efficient
     * memory access.
     */
    alignas(64) _Atomic uint32_t child_dirs_remaining; //   8
    uint32_t parent_idx;                               //   4
    uint32_t depth;                                    //   4
    dev_t dev;                                         //   8
    ino_t ino;                                         //   8
    char name[NAME_MAX + 1];                           // 256
    uint16_t name_len;                                 //   2
} QueueNode;                                           // 384 bytes total
/**
 * @brief RingSlot structure for representing a slot in the ring buffer.
 *
 * This structure is used to represent a slot in the ring buffer. It contains
 * information about the sequence number and the index of the node in the queue.
 * The structure is aligned to 64 bytes for efficient memory access.
 */
typedef struct {
    /**
     * @brief The sequence number for the ring slot.
     *
     * This atomic variable represents the sequence number for the ring slot. It is
     * used to manage the order of operations in the ring buffer and ensure proper
     * synchronization between threads. The variable is aligned to 64 bytes for
     * efficient memory access.
     */
    alignas(64) _Atomic uint32_t sequence;
    /**
     * @brief The index of the node in the queue.
     *
     * This variable represents the index of the node in the queue associated with
     * this ring slot. It is used to access the corresponding directory node in the
     * queue. The variable is aligned to 64 bytes for efficient memory access.
     */
    uint32_t node_idx;
} RingSlot;

/*╭──────────────────────────────────────────────────────────────╮
  │ OUTPUT BUFFER                                                │
  ╰──────────────────────────────────────────────────────────────╯*/
/**
 * @brief OutputBuffer structure for managing output data.
 *
 * This structure is used to manage output data. It contains a length field
 * indicating the current length of the data and a character array to hold
 * the output data. The size of the character array is defined by OUTPUT_BUF_SIZE.
 */
typedef struct {
    size_t len;
    char data[OUTPUT_BUF_SIZE];
} OutputBuffer;
/*╭──────────────────────────────────────────────────────────────╮
  │ DIRCOLORS                                                    │
  ╰──────────────────────────────────────────────────────────────╯*/

#define EXT_MAP_CAP 512 // Power of 2; ~120 standard LS_COLORS entries give <25% load factor

typedef struct {
    const char *ext;  // Points into dc->raw_buf (e.g., ".tar", ".gz"), or nullptr if empty
    const char *code; // Points into dc->raw_buf (e.g., "01;31")
    uint32_t hash;
    size_t ext_len;
    union {
        uint64_t inline_ext;
        char inline_str[8];
    };
} ExtSlot;

typedef struct {
    ExtSlot slots[EXT_MAP_CAP];
} ExtColorMap;

typedef enum { GLOB_EXACT,
               GLOB_SUFFIX,
               GLOB_FNMATCH } GlobKind;

typedef struct {
    const char *pattern; // for GLOB_SUFFIX, points past '*' (e.g. "~")
    const char *code;
    uint16_t len;
    GlobKind kind;
} ColorRule;

typedef struct {
    const char *rs, *fi, *di, *ln, *or_code, *pi, *so, *bd, *cd, *ex, *su, *sg, *tw, *ow, *st;
    ColorRule *globs;
    size_t glob_count;
    char *raw_buf;
    ExtColorMap ext_map;
} DirColors;

/*╭──────────────────────────────────────────────────────────────╮
  │ THREAD LOCAL                                                 │
  ╰──────────────────────────────────────────────────────────────╯*/
/**
 * @brief ThreadLocal structure for managing thread-local data.
 *
 * This structure is used to manage thread-local data. It contains various fields
 * related to the thread's state, including pointers to the stage arena, stage queue,
 * path data, output buffer, and other relevant information. The structure also
 * includes fields for tracking the thread's ID, depth, device ID, inode number,
 * and other details. Additionally, it contains a LogCtx structure for logging purposes.
 */
typedef struct {
    void *stage_arena;
    /**
     * @brief Pointer to the current stage node in the queue.
     *
     * This pointer points to the current stage node in the queue. It is used to
     * manage the processing of directory nodes in a thread-local manner. The
     * pointer is aligned to 64 bytes for efficient memory access.
     */
    alignas(64) QueueNode *stage;
    char *path_data;
    size_t stage_arena_size;
    size_t stage_queue_size;
    size_t stage_name_size;
    /**
     * @brief Pointer to the output buffer for managing output data.
     *
     * This pointer points to the output buffer used for managing output data.
     * It is used to store and manage the output generated by the thread. The
     * pointer is aligned to 64 bytes for efficient memory access.
     */
    OutputBuffer *output_buffer;
    uint32_t parent_idx;           //   4
    uint32_t name_len;             //   4
    uint32_t child_dirs_remaining; //   4
    uint32_t depth;                //   4
    dev_t dev;                     //   8
    ino_t ino;                     //   8
    uint32_t cum_path_offset;
    uint32_t queue_idx;
    uint32_t stage_idx;
    uint32_t thread_id;
    char *d_name;
    uint32_t d_name_len;
    char parent_path[MAX_PATH_LEN];
    char tmp_name[NAME_MAX];
    bool ext_uppercase;
    uint32_t parent_path_len;
    char *path;
    uint32_t path_len;
    int dir_fd;
    const char *dir_code;
    size_t dir_code_len;
    bool f_colors;
    struct stat *sb;
    bool sb_cached;
    unsigned char effective_type;
    char *dir_buf;
    LogCtx log_ctx;
    char emsg[MAXLEN];
} ThreadLocal;
/*╭──────────────────────────────────────────────────────────────╮
  │ GLOBAL CONTEXT                                               │
  ╰──────────────────────────────────────────────────────────────╯*/
/**
 * @brief GlobalContext structure for managing global state.
 *
 * This structure is used to manage the global state of the application. It contains
 * various fields related to the application's configuration, including pointers to
 * the arena, path data, queue, and other relevant information. The structure also
 * includes fields for tracking the number of active tasks, thread IDs, enqueue and
 * dequeue positions, and other details. Additionally, it contains fields for logging,
 * error handling, and timestamp management.
 */
typedef struct {
    void *arena;
    alignas(64) char *path_data;
    alignas(64) _Atomic uint32_t path_offset;
    alignas(64) _Atomic uint32_t shut_down;
    alignas(64) _Atomic uint32_t active_tasks;
    alignas(64) _Atomic uint32_t queue_idx;
    alignas(64) _Atomic uint32_t thread_id;
    alignas(64) _Atomic uint32_t enqueue_pos;
    alignas(64) _Atomic uint32_t dequeue_pos;
    alignas(64) _Atomic uint32_t work_epoch;
    alignas(64) _Atomic uint32_t waiting_workers;
    alignas(64) RingSlot ring[QUEUE_NODES];
    alignas(64) _Atomic uint64_t free_head;
    alignas(64) _Atomic uint32_t output_futex;
    alignas(64) QueueNode *queue;
    //  } GlobalSharedContext;
    //  // Above to be separated into GlobalSharedContext
    //  // GlobalContext is read-only for threads
    //  typedef struct {
    size_t arena_bytes;
    size_t queue_bytes;
    size_t path_bytes;
    _Atomic size_t file_count;
    _Atomic size_t error_count;
    _Atomic size_t log_error_count;
    pthread_t *threads;
    int nthreads;
    int rthreads;
    long start;
    uintmax_t user_id;
    char *user_name;
    off_t file_size_min;
    int err_fd;
    int log_fd;
    int rmet_fd;
    char *rmet_file_spec;
    char log_file_spec[MAX_PATH_LEN];
    long flags;
    long start_nsec;
    long start_sec;
    long p_int_nsec;
    long p_int_sec;
    time_t after;
    time_t before;
    uint32_t max_depth;
    int reg_flags;
    char base_path[MAX_PATH_LEN];
    DirColors dc;
    const char *dir_code;
    size_t dir_code_len;
    char *re;
    char *ere;
    char *sbuffer;
    regex_t compiled_re;
    regex_t compiled_ere;
    unsigned char include_perms;
    unsigned char include_types;
    unsigned char include_xtypes;
    unsigned char suppress_types;
    int output_type;
    char when_fast_output;
    bool fast_output;
    char log_record[MAX_LOG_RECORD_LEN];
    bool f_report_nthreads;
    bool f_logging;
    bool f_colors;
    char when_colors;
    bool unlink;
    bool xdev;
    bool depth_first;
    bool ignore_case;
    bool sort;
    bool sort_reverse;
    bool include_hidden;
    bool hidden_only;
    bool follow_links;
    bool cycle_check;
    bool badlink_check;
    int disp_timestamp_style;
    int file_timestamp_style;
    ll_e disp_level_mask;
    ll_e file_level_mask;
    bool only_errors;
    bool count_errors;
    bool count;
    bool count_silently;
} GlobalContext;

// LOG LEVELS
// C-CONFIG, I- INFO, E-ERROR, 4-DEBUG, Y-CYCLE, B-BADLINK,
// N-ENQUEUE, D-DEQUEUE, A-ALL, O-ONLY_ERRORS, T-THREADS, S- SPIN_COUNT
#define print_file_type(mask, lf_type, dt_type, name)                             \
    {                                                                             \
        fprintf(stderr, "%c %08b (%3d) %08b (%2d) %s\n",                          \
                (mask & lf_type) ? '*' : ' ', lf_type, lf_type, dt_type, dt_type, \
                name);                                                            \
    }

/*╭──────────────────────────────────────────────────────────────╮
  │ MEMORY USAGE STATISTICS                                      │
  ╰──────────────────────────────────────────────────────────────╯*/
typedef struct {
    uintptr_t stack_max;
    uintptr_t stack_base;
    uintptr_t current_sp;
    void *heap_base;
    long heap_used;
    long stack_used;
} MemMetrics;

/*╭──────────────────────────────────────────────────────────────╮
  │ MISCELANEOUS                                                 │
  ╰──────────────────────────────────────────────────────────────╯*/
typedef enum {
    TS_SUCCESS = 0,
    TS_ERROR = 1,
    TS_MATCH = 2,
    TS_MATCH_PLUS_ERROR = 3,
} TerminationStatus;

/*╭──────────────────────────────────────────────────────────────╮
  │ FUNCTION PROTOTYPES                                          │
  ╰──────────────────────────────────────────────────────────────╯*/
unsigned long a_to_ul(const char *);
int a_toi(char *, bool *);
bool is_symlink_to_dir(const char *);
bool expand_tilde(char *, uint);
bool is_directory(const char *);
bool is_valid_regex(const char *);
char *get_local_timestamp();
char *get_user_str(char *, size_t);
char *get_ip_addresses(char *, uint);
bool is_newer(char *, char *);
int str_to_args(char **, char *, uint);
size_t ssnprintf(char *, size_t, const char *, ...);
size_t strnz__cpy(char *, const char *, size_t);
size_t strnz__cat(char *, const char *, size_t);
size_t strnz__pcat(char *d, size_t pos, const char *s, size_t max_len);
char *strerror__r(int errnum, char *buf, size_t buflen);
void get_proc_memory();
void iso8601_timestamp(GlobalContext *__G, LogCtx *log_ctx, bool local);
void coders_timestamp(LogCtx *log_ctx);
void initialize_timer(GlobalContext *__G, LogCtx *log_ctx);
void initialize_thread_timer(GlobalContext *__G, LogCtx *log_ctx);
void debug_out(GlobalContext *__G, int, char **);
bool run_lf(GlobalContext *__G, int, char **);
int sort_lf_output(GlobalContext *__G, int, char **);
void *worker(void *arg);
void *finder(GlobalContext *__G, ThreadLocal *__tl);
int print_file(GlobalContext *__G, ThreadLocal *__tl);
void flush_output_buffer(GlobalContext *, ThreadLocal *__tl);
bool append_output_buffer(GlobalContext *__G, ThreadLocal *__tl, const char *path, size_t path_len, bool append_slash);
bool append_output_buffer_with_color(GlobalContext *__G, ThreadLocal *__tl, const char *path, size_t path_len);
void finalize_dir_node(GlobalContext *__G, size_t node_offset);
bool global_arena_create(GlobalContext *__G);
void global_arena_destroy(GlobalContext *__G);
static inline void release_directory_chain(GlobalContext *__G, uint32_t q_pos);
void push_root_node(GlobalContext *__G, dev_t dev, ino_t ino);
bool mpmc_enqueue(GlobalContext *__G, QueueNode *node, const char *path, size_t len);
bool mpmc_enqueue_staged(GlobalContext *, ThreadLocal *__tl);
bool mpmc_bulk_enqueue(GlobalContext *__G, ThreadLocal *__tl);
bool mpmc_dequeue(GlobalContext *__G, uint32_t *dequeue_pos);
char *path_data_init(GlobalContext *__G, LogCtx *log_ctx);
void path_data_destroy(GlobalContext *__G);
size_t flush_ch(GlobalContext *__G, ThreadLocal *__tl);
time_t parse_local_date_time(const char *s);
char *format_local_timestamp(time_t t, char *buf, size_t n);
bool expand_tilde(char *str, uint path_maxlen);
char *rep_substring(const char *org_s, const char *tgt_s, const char *rep_s);
size_t vssnprintf(char *buf, size_t buf_size, const char *format, va_list args);
size_t ssnprintf(char *buf, size_t buf_size, const char *format, ...);
bool is_symlink_to_dir(const char *path);
unsigned long a_to_ul(const char *str);
int a_toi(char *s, bool *a_toi_error);
size_t strnz__cpy(char *d, const char *s, size_t max_len);
size_t strnz__cat(char *d, const char *s, size_t max_len);
bool is_directory(const char *path);
bool is_valid_regex(const char *pattern);
void build_path(ThreadLocal *__tl, char *file_name);
void flush_stage_buffer(GlobalContext *__G, ThreadLocal *__tl);

/*╭──────────────────────────────────────────────────────────────╮
  │ DIRCOLORS                                                    │
  ╰──────────────────────────────────────────────────────────────╯*/

static const char *lookup_entry_color(const DirColors *dc, ThreadLocal *__tl, unsigned char d_type);
static const char *color_from_stat(ThreadLocal *__tl, const DirColors *dc, bool check_broken_link);
static inline const char *lookup_ext_color(ThreadLocal *__tl, const DirColors *dc, char *name, size_t name_len);
static void parse_ls_colors(DirColors *dc);
static inline uint32_t fnv1a_hash(const char *s, size_t len);
static void ext_map_insert(ExtColorMap *map, const char *ext, size_t ext_len, const char *code);
static inline const char *ext_map_find(const ExtColorMap *map, char *ext, size_t ext_len);
static inline bool is_simple_ext_rule(const char *key, const char **out_ext, size_t *out_len);

/*╭──────────────────────────────────────────────────────────────╮
  │ LOGGING                                                      │
  ╰──────────────────────────────────────────────────────────────╯*/
void log_open(GlobalContext *__G, LogCtx *log_ctx, size_t thread_id);
void log_close(LogCtx *log_ctx);
ATTR_FORMAT(printf, 7, 8)
void log_write(const ll_e level, GlobalContext *__G, LogCtx *log_ctx, const char *file,
               const char *func, const int line, const char *fmt, ...);
void log_write_disp(const ll_e level, GlobalContext *__G, LogCtx *log_ctx, const char *file,
                    const char *func, const int line, const char *fmt, ...);
void log_write_file(const ll_e level, GlobalContext *__G, LogCtx *log_ctx, const char *file,
                    const char *func, const int line, const char *fmt, ...);
/**
 * @brief Macro for logging messages with a specified log level.
 *
 * This macro simplifies the process of logging messages by automatically
 * providing the file name, function name, and line number where the log
 * statement is invoked. It calls the `log_write` function with the specified
 * log level and format string, along with any additional arguments.
 *
 * @param level The log level (e.g., LOG_LEVEL_INFO, LOG_LEVEL_ERROR).
 * @param fmt The format string for the log message.
 * @param ... Additional arguments to be formatted into the log message.
 */
#define lf_log(level, fmt, ...)                                     \
    {                                                               \
        if (__G->disp_level_mask & ll_t[level].bits) {              \
            log_write_disp(level, __G, log_ctx, __FILE__, __func__, \
                           __LINE__, fmt, ##__VA_ARGS__);           \
        }                                                           \
        if (__G->file_level_mask & ll_t[level].bits) {              \
            log_write_file(level, __G, log_ctx, __FILE__, __func__, \
                           __LINE__, fmt, ##__VA_ARGS__);           \
        }                                                           \
    }
void rmet_write(GlobalContext *__G, char *obj_name, void *obj_addr, size_t obj_size);
/**
 * @brief Macro for logging memory usage statistics.
 *
 * This macro simplifies the process of logging memory usage statistics by
 * calling the `rmet_write` function with the specified object name, address,
 * and size. It is used to log information about memory usage in the application.
 *
 * @param obj_name The name of the object being logged.
 * @param obj_addr The address of the object being logged.
 * @param obj_size The size of the object being logged.
 */
#define rmet_log(obj_name, obj_addr, obj_size)         \
    {                                                  \
        rmet_write(__G, obj_name, obj_addr, obj_size); \
    }

#ifdef __cplusplus
}
#endif
