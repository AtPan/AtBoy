#define _POSIX_C_SOURCE 200809L

#include "test.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int s_color = 0;

#define RESET (s_color ? "\033[0m" : "")
#define BOLD (s_color ? "\033[1m" : "")
#define DIM (s_color ? "\033[2m" : "")
#define RED (s_color ? "\033[31m" : "")
#define GREEN (s_color ? "\033[32m" : "")
#define YELLOW (s_color ? "\033[33m" : "")
#define CYAN (s_color ? "\033[36m" : "")

#define LINE "------------------------------------------------------------"

void sm83_report_init(void) { s_color = isatty(fileno(stdout)); }

void sm83_report_header(void) {
    printf("\n");
    printf("%s%s", BOLD, CYAN);
    printf("  +----------------------------------------------------------+\n");
    printf("  |                                                          |\n");
    printf("  |                 ATBOY / SM83 TEST SUITE                  |\n");
    printf("  |                                                          |\n");
    printf("  |              SingleStepTests CPU Validation             |\n");
    printf("  |                                                          |\n");
    printf("  +----------------------------------------------------------+\n");
    printf("%s", RESET);

    printf("\n");
    printf("  %sRunning SM83 instruction tests...%s\n\n", DIM, RESET);
}

#define SM83_LOG_ROOT "./test/sm83_log"

void sm83_report_failure(const char *name, const char *details) {
    if (name == NULL || details == NULL)
        return;

    // Expected format: "5a 123"
    const char *space = strchr(name, ' ');

    if (space != name + 2 || space[1] == '\0') {
        fprintf(stderr, "Invalid test name: %s\n", name);
        return;
    }

    const char *test_id = space + 1;

    // Ensure the test ID is safe to use as a filename.
    for (const unsigned char *p = (const unsigned char *)test_id; *p; p++) {
        if ((*p < '0' || *p > '9') && (*p < 'a' && *p > 'f')) {
            fprintf(stderr, "Invalid test ID (%c): %s\n", *p, test_id);
            return;
        }
    }

    // Construct the opcode directory: ./test/sm83_log/xx
    char dir[sizeof(SM83_LOG_ROOT) + 3];
    snprintf(dir, sizeof(dir), "%s/%.2s", SM83_LOG_ROOT, name);

    // Create the parent and opcode directories.
    if (mkdir("./test", 0755) != 0 && errno != EEXIST) {
        perror("./test");
        return;
    }

    if (mkdir(SM83_LOG_ROOT, 0755) != 0 && errno != EEXIST) {
        perror(SM83_LOG_ROOT);
        return;
    }

    if (mkdir(dir, 0755) != 0 && errno != EEXIST) {
        perror(dir);
        return;
    }

    // Construct the report filename: ./test/sm83_log/xx/dddd.txt
    size_t fname_size = strlen(dir) + 1 + strlen(test_id) + sizeof(".txt");
    char *fname = malloc(fname_size);

    if (fname == NULL) {
        perror("malloc");
        return;
    }

    snprintf(fname, fname_size, "%s/%s.txt", dir, test_id);

    // Open the individual test report.
    FILE *fh = fopen(fname, "w");

    if (fh == NULL) {
        perror(fname);
        free(fname);
        return;
    }

    fprintf(fh, "  [FAIL] %s\n", name);

    const char *p = details;

    while (*p) {
        fputs("         ", fh);

        while (*p && *p != '\n')
            fputc(*p++, fh);

        fputc('\n', fh);

        if (*p == '\n')
            p++;
    }

    fclose(fh);
    free(fname);
}

void sm83_report_opcode(const char *filename, size_t passed, size_t failed) {
    size_t total = passed + failed;

    if (failed) {
        printf("  %s[FAIL]%s %-36s %s%zu passed%s / %s%zu failed%s\n", RED,
               RESET, filename, GREEN, passed, RESET, RED, failed, RESET);
    } else {
        printf("  %s[PASS]%s %-36s %s%zu/%zu tests%s\n", GREEN, RESET, filename,
               GREEN, passed, total, RESET);
    }
}

void sm83_report_summary(size_t passed, size_t failed, size_t errors,
                         double elapsed) {
    size_t total = passed + failed;

    double percentage = total ? (double)passed / (double)total * 100.0 : 0.0;

    printf("\n");
    printf("  %s%s%s\n", BOLD, LINE, RESET);
    printf("                    TEST RESULTS\n");
    printf("  %s%s%s\n\n", BOLD, LINE, RESET);

    printf("  Total tests:       %zu\n", total);

    printf("  Passed:            %s%zu%s\n", GREEN, passed, RESET);

    printf("  Failed:            %s%zu%s\n", failed ? RED : GREEN, failed,
           RESET);

    printf("  Loading errors:    %s%zu%s\n", errors ? YELLOW : GREEN, errors,
           RESET);

    printf("  Success rate:      %.2f%%\n", percentage);

    printf("  Execution time:    %.2f seconds\n", elapsed);

    printf("\n");

    if (failed == 0 && errors == 0 && total > 0) {
        printf("  %s%sALL TESTS PASSED!%s\n", BOLD, GREEN, RESET);
    } else {
        printf("  %s%sTEST SUITE FAILED%s\n", BOLD, RED, RESET);
    }

    printf("\n");
    printf("  %s%s%s\n\n", BOLD, LINE, RESET);
}
