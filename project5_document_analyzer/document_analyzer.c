/*
 * document_analyzer.c - Multi-threaded Document Search and Analysis System
 *
 * Each input file is processed by its own POSIX thread. A thread counts
 * the file's lines, finds every case-insensitive occurrence of the keyword,
 * records the matching line numbers and writes its own report file
 * (<name>_report.txt). Threads share no mutable data - every thread owns
 * one ThreadTask - so no mutexes are needed.
 *
 * Usage: ./document_analyzer "keyword" file1.txt [file2.txt ...]
 */
#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define REPORT_PATH_LEN 512
#define ERROR_LEN       (REPORT_PATH_LEN + 128)

typedef enum {
    STATUS_PENDING,
    STATUS_COMPLETED,          /* processed, keyword found          */
    STATUS_NO_MATCH,           /* processed, keyword not found      */
    STATUS_INPUT_ERROR,        /* input could not be opened/read    */
    STATUS_REPORT_ERROR,       /* analysis ok, report write failed  */
    STATUS_MEMORY_ERROR,
    STATUS_THREAD_ERROR        /* pthread_create() failed           */
} TaskStatus;

/* Everything one thread needs (input) and produces (output). */
typedef struct {
    /* input */
    int         threadNum;
    const char *inputFile;
    const char *keyword;
    char        reportFile[REPORT_PATH_LEN];

    /* results */
    long        totalLines;
    long        occurrences;
    long        matchingLines;
    long       *matchLineNumbers;   /* dynamic array of line numbers */
    size_t      matchCount;
    size_t      matchCapacity;

    /* state */
    pthread_t   tid;
    int         created;            /* 1 if pthread_create succeeded */
    TaskStatus  status;
    char        error[ERROR_LEN];
} ThreadTask;

/* ====================================================================
 * Keyword searching
 * ================================================================== */

/* Count non-overlapping, case-insensitive occurrences of keyword in line. */
static long count_occurrences(const char *line, const char *keyword, size_t keyLen) {
    long count = 0;
    const char *p = line;
    while (*p) {
        size_t i = 0;
        while (i < keyLen && p[i] &&
               tolower((unsigned char)p[i]) == tolower((unsigned char)keyword[i]))
            i++;
        if (i == keyLen) {
            count++;
            p += keyLen;
        } else {
            p++;
        }
    }
    return count;
}

/* Append a line number to the task's match list. Returns 0 on OOM. */
static int record_match_line(ThreadTask *task, long lineNo) {
    if (task->matchCount == task->matchCapacity) {
        size_t newCap = task->matchCapacity ? task->matchCapacity * 2 : 16;
        long *tmp = realloc(task->matchLineNumbers, newCap * sizeof *tmp);
        if (tmp == NULL) return 0;
        task->matchLineNumbers = tmp;
        task->matchCapacity = newCap;
    }
    task->matchLineNumbers[task->matchCount++] = lineNo;
    return 1;
}

/* Scan the whole input file and fill in the task's statistics.
 * Returns the resulting status. */
static TaskStatus analyze_file(ThreadTask *task) {
    FILE *fp = fopen(task->inputFile, "r");
    if (fp == NULL) {
        snprintf(task->error, sizeof task->error, "cannot open input file: %s", strerror(errno));
        return STATUS_INPUT_ERROR;
    }

    size_t keyLen = strlen(task->keyword);
    char *line = NULL;
    size_t cap = 0;
    ssize_t len;
    TaskStatus result = STATUS_COMPLETED;

    errno = 0;
    while ((len = getline(&line, &cap, fp)) != -1) {
        task->totalLines++;
        long n = count_occurrences(line, task->keyword, keyLen);
        if (n > 0) {
            task->occurrences += n;
            task->matchingLines++;
            if (!record_match_line(task, task->totalLines)) {
                snprintf(task->error, sizeof task->error, "out of memory recording matches");
                result = STATUS_MEMORY_ERROR;
                break;
            }
        }
    }
    if (result == STATUS_COMPLETED && ferror(fp)) {
        snprintf(task->error, sizeof task->error, "read error: %s", strerror(errno));
        result = STATUS_INPUT_ERROR;
    }
    free(line);
    fclose(fp);

    if (result == STATUS_COMPLETED && task->occurrences == 0)
        result = STATUS_NO_MATCH;
    return result;
}

/* ====================================================================
 * Reporting
 * ================================================================== */

static const char *status_text(TaskStatus s) {
    switch (s) {
        case STATUS_PENDING:      return "Pending";
        case STATUS_COMPLETED:    return "Completed";
        case STATUS_NO_MATCH:     return "Completed (keyword not found)";
        case STATUS_INPUT_ERROR:  return "Failed (input file error)";
        case STATUS_REPORT_ERROR: return "Failed (report file error)";
        case STATUS_MEMORY_ERROR: return "Failed (memory allocation error)";
        case STATUS_THREAD_ERROR: return "Failed (thread creation error)";
    }
    return "Unknown";
}

/* Write the per-file report. Returns 0 on success, -1 on failure. */
static int generate_report(ThreadTask *task) {
    FILE *out = fopen(task->reportFile, "w");
    if (out == NULL) {
        snprintf(task->error, sizeof task->error, "cannot create report '%s': %s",
                 task->reportFile, strerror(errno));
        return -1;
    }

    char stamp[32];
    time_t now = time(NULL);
    struct tm tmNow;
    localtime_r(&now, &tmNow);
    strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", &tmNow);

    fprintf(out, "==================================================\n");
    fprintf(out, "            DOCUMENT ANALYSIS REPORT\n");
    fprintf(out, "==================================================\n");
    fprintf(out, "Generated             : %s\n", stamp);
    fprintf(out, "Processed by thread   : %d\n", task->threadNum);
    fprintf(out, "Input file            : %s\n", task->inputFile);
    fprintf(out, "Search keyword        : %s (case-insensitive)\n", task->keyword);
    fprintf(out, "Total lines processed : %ld\n", task->totalLines);
    fprintf(out, "Keyword occurrences   : %ld\n", task->occurrences);
    fprintf(out, "Matching lines        : %ld\n", task->matchingLines);
    fprintf(out, "Line numbers          : ");
    if (task->matchCount == 0) {
        fprintf(out, "none");
    } else {
        for (size_t i = 0; i < task->matchCount; i++)
            fprintf(out, "%s%ld", i ? ", " : "", task->matchLineNumbers[i]);
    }
    fprintf(out, "\n");
    fprintf(out, "Processing status     : %s\n", status_text(task->status));
    if (task->error[0])
        fprintf(out, "Error details         : %s\n", task->error);
    fprintf(out, "==================================================\n");

    int failed = ferror(out);
    if (fclose(out) != 0 || failed) {
        snprintf(task->error, sizeof task->error, "error writing report '%s'", task->reportFile);
        return -1;
    }
    return 0;
}

/* ====================================================================
 * Thread entry point
 * ================================================================== */

static void *process_file(void *arg) {
    ThreadTask *task = arg;

    printf("[Thread %d] Processing %s ...\n", task->threadNum, task->inputFile);
    task->status = analyze_file(task);

    /* A report is written for every file, including failed ones, so the
     * failure reason is recorded on disk. */
    if (generate_report(task) != 0 &&
        (task->status == STATUS_COMPLETED || task->status == STATUS_NO_MATCH))
        task->status = STATUS_REPORT_ERROR;

    switch (task->status) {
        case STATUS_COMPLETED:
            printf("[Thread %d] Successfully processed %s (%ld occurrence(s) on %ld line(s))\n",
                   task->threadNum, task->inputFile, task->occurrences, task->matchingLines);
            break;
        case STATUS_NO_MATCH:
            printf("[Thread %d] Successfully processed %s - keyword not found\n",
                   task->threadNum, task->inputFile);
            break;
        default:
            fprintf(stderr, "[Thread %d] ERROR processing %s: %s\n",
                    task->threadNum, task->inputFile, task->error);
    }
    return NULL;
}

/* ====================================================================
 * Setup and summary (main thread)
 * ================================================================== */

/* Build "<dir>/<basename-without-extension>_report.txt" next to the input. */
static void build_report_path(const char *input, int threadNum, int disambiguate,
                              char *out, size_t size) {
    const char *slash = strrchr(input, '/');
    const char *base = slash ? slash + 1 : input;
    const char *dot = strrchr(base, '.');
    int stemLen = (int)(dot && dot != base ? (size_t)(dot - base) : strlen(base));
    int dirLen = (int)(base - input);

    if (disambiguate)
        snprintf(out, size, "%.*s%.*s_%d_report.txt", dirLen, input, stemLen, base, threadNum);
    else
        snprintf(out, size, "%.*s%.*s_report.txt", dirLen, input, stemLen, base);
}

/* Allocate and initialise one task per input file. */
static ThreadTask *init_thread_args(int fileCount, char **files, const char *keyword) {
    ThreadTask *tasks = calloc((size_t)fileCount, sizeof *tasks);
    if (tasks == NULL) return NULL;

    for (int i = 0; i < fileCount; i++) {
        tasks[i].threadNum = i + 1;
        tasks[i].inputFile = files[i];
        tasks[i].keyword = keyword;
        tasks[i].status = STATUS_PENDING;
        build_report_path(files[i], i + 1, 0, tasks[i].reportFile, REPORT_PATH_LEN);
    }
    /* Two inputs with the same name would overwrite each other's report. */
    for (int i = 0; i < fileCount; i++)
        for (int j = 0; j < i; j++)
            if (strcmp(tasks[i].reportFile, tasks[j].reportFile) == 0) {
                build_report_path(files[i], i + 1, 1, tasks[i].reportFile, REPORT_PATH_LEN);
                break;
            }
    return tasks;
}

static void display_results(const ThreadTask *tasks, int count) {
    int ok = 0;
    printf("\n===== PROCESSING SUMMARY =====\n\n");
    for (int i = 0; i < count; i++) {
        const ThreadTask *t = &tasks[i];
        printf("%s: %s\n", t->inputFile, status_text(t->status));
        if (t->status == STATUS_COMPLETED || t->status == STATUS_NO_MATCH) {
            printf("    lines=%ld  occurrences=%ld  matching lines=%ld  report=%s\n",
                   t->totalLines, t->occurrences, t->matchingLines, t->reportFile);
            ok++;
        } else if (t->error[0]) {
            printf("    reason: %s\n", t->error);
        }
    }
    printf("\n");
    if (ok == count) {
        printf("All processing tasks completed.\n");
        printf("Reports generated successfully.\n");
    } else {
        printf("%d of %d file(s) processed successfully; %d failed.\n", ok, count, count - ok);
    }
}

static void free_tasks(ThreadTask *tasks, int count) {
    for (int i = 0; i < count; i++) free(tasks[i].matchLineNumbers);
    free(tasks);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s \"keyword\" file1.txt [file2.txt ...]\n", argv[0]);
        return EXIT_FAILURE;
    }
    const char *keyword = argv[1];
    if (keyword[0] == '\0') {
        fprintf(stderr, "Error: the search keyword must not be empty.\n");
        return EXIT_FAILURE;
    }

    int fileCount = argc - 2;
    ThreadTask *tasks = init_thread_args(fileCount, &argv[2], keyword);
    if (tasks == NULL) {
        fprintf(stderr, "Error: could not allocate memory for thread arguments.\n");
        return EXIT_FAILURE;
    }

    printf("===== MULTI-THREADED DOCUMENT ANALYZER =====\n\n");
    printf("Search Keyword: %s\n", keyword);
    printf("Number of Input Files: %d\n\n", fileCount);

    /* Create one thread per file. */
    for (int i = 0; i < fileCount; i++) {
        int rc = pthread_create(&tasks[i].tid, NULL, process_file, &tasks[i]);
        if (rc != 0) {
            tasks[i].status = STATUS_THREAD_ERROR;
            snprintf(tasks[i].error, ERROR_LEN, "pthread_create failed: %s", strerror(rc));
            fprintf(stderr, "[Main] Failed to create thread %d for %s: %s\n",
                    i + 1, tasks[i].inputFile, strerror(rc));
            continue;
        }
        tasks[i].created = 1;
        printf("[Main] Created thread %d for %s\n", i + 1, tasks[i].inputFile);
    }

    /* Wait for every successfully created thread. */
    for (int i = 0; i < fileCount; i++) {
        if (!tasks[i].created) continue;
        int rc = pthread_join(tasks[i].tid, NULL);
        if (rc != 0)
            fprintf(stderr, "[Main] Failed to join thread %d: %s\n", i + 1, strerror(rc));
    }

    display_results(tasks, fileCount);

    int allOk = 1;
    for (int i = 0; i < fileCount; i++)
        if (tasks[i].status != STATUS_COMPLETED && tasks[i].status != STATUS_NO_MATCH)
            allOk = 0;

    free_tasks(tasks, fileCount);
    return allOk ? EXIT_SUCCESS : EXIT_FAILURE;
}
