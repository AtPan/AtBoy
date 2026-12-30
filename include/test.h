#ifndef _TEST_H
#define _TEST_H

#include "atboy/system.h"
#include "cJSON.h"
#include <stdio.h>

struct sm83_ram_entry {
    uint16_t addr;
    uint8_t data;
};

struct sm83_cycle {
    uint16_t addr;
    uint8_t data;

    int has_addr;
    int has_data;

    char mode[4];
};

struct sm83_state {
    uint16_t pc;
    uint16_t sp;

    uint8_t a;
    uint8_t b;
    uint8_t c;
    uint8_t d;
    uint8_t e;
    uint8_t f;
    uint8_t h;
    uint8_t l;

    uint8_t ime;
    uint8_t ie;

    struct sm83_ram_entry *ram;
    size_t ram_count;
};

struct sm83_test {
    char *name;

    struct sm83_state initial;
    struct sm83_state final;

    struct sm83_cycle *cycles;
    size_t cycle_count;
};

#include <stddef.h>

void sm83_report_init(void);
void sm83_report_header(void);

void sm83_report_failure(const char *name, const char *details);

void sm83_report_opcode(const char *filename, size_t passed, size_t failed);

void sm83_report_summary(size_t passed, size_t failed, size_t errors,
                         double elapsed);

extern size_t sm83_tests_passed(void);
extern size_t sm83_tests_failed(void);

#endif
