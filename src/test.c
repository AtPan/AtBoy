#include "test.h"
#include "atboy/bus.h"
#include "atboy/system.h"
#include "cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TEST_DIR "./test/sm83/"

static char *read_file(const char *filename);
static int parse_state(const cJSON *json, struct sm83_state *state);
static int parse_cycles(const cJSON *json, struct sm83_test *test);
static int execute_test(struct sm83_test *test);
static int sm83_load_tests(const char *filename);
static void json_error(const char *field, const cJSON *item);

static size_t s_pass = 0;
static size_t s_fail = 0;

int main(int argc, const char **);

#define SM83_TEST_DIR "./test/sm83/"

int main(int argc, const char *argv[]) {
    (void)argc;
    (void)argv;
    char filename[256];

    size_t errors = 0;

    sm83_report_init();
    sm83_report_header();

    clock_t start = clock();

    for (unsigned int op = 0x00; op <= 0xFF; op++) {
        snprintf(filename, sizeof(filename), SM83_TEST_DIR "%02x.json", op);

        extern void __atboy_reset_flat(void);
        __atboy_reset_flat();
        if (!sm83_load_tests(filename)) {
            fprintf(stderr, "Failed to load %s\n", filename);
            errors++;
        }
    }

    clock_t end = clock();

    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;

    sm83_report_summary(sm83_tests_passed(), sm83_tests_failed(), errors,
                        elapsed);

    return (sm83_tests_failed() || errors) ? 1 : 0;
}

static char *read_file(const char *filename) {
    FILE *fp = fopen(filename, "rb");

    if (!fp)
        return NULL;

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }

    long size = ftell(fp);

    if (size < 0 || fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }

    char *buffer = malloc((size_t)size + 1);

    if (!buffer) {
        fclose(fp);
        return NULL;
    }

    size_t n = fread(buffer, 1, (size_t)size, fp);

    fclose(fp);

    if (n != (size_t)size) {
        free(buffer);
        return NULL;
    }

    buffer[n] = '\0';

    return buffer;
}

static int parse_state(const cJSON *json, struct sm83_state *state) {
    if (!cJSON_IsObject(json)) {
        json_error("state", json);
        return 0;
    }

#define GET_REG(reg)                                                           \
    do {                                                                       \
        const cJSON *tmp = cJSON_GetObjectItemCaseSensitive(json, #reg);       \
        if (!cJSON_IsNumber(tmp)) {                                            \
            json_error(#reg, tmp);                                             \
            return 0;                                                          \
        }                                                                      \
        state->reg = (uint8_t)tmp->valueint;                                   \
    } while (0)

#define GET_REG_OPTIONAL(reg)                                                  \
    do {                                                                       \
        const cJSON *tmp = cJSON_GetObjectItemCaseSensitive(json, #reg);       \
        state->reg =                                                           \
            (uint8_t)((tmp && cJSON_IsNumber(tmp)) ? tmp->valueint : 0);       \
    } while (0)

    const cJSON *item;

    item = cJSON_GetObjectItemCaseSensitive(json, "pc");

    if (!cJSON_IsNumber(item)) {
        json_error("pc", item);
        return 0;
    }

    state->pc = (uint16_t)item->valueint;

    item = cJSON_GetObjectItemCaseSensitive(json, "sp");

    if (!cJSON_IsNumber(item)) {
        json_error("sp", item);
        return 0;
    }

    state->sp = (uint16_t)item->valueint;

    GET_REG(a);
    GET_REG(b);
    GET_REG(c);
    GET_REG(d);
    GET_REG(e);
    GET_REG(f);
    GET_REG(h);
    GET_REG(l);
    GET_REG(ime);
    GET_REG_OPTIONAL(ie);

#undef GET_REG
#undef GET_REG_OPTIONAL

    const cJSON *ram = cJSON_GetObjectItemCaseSensitive(json, "ram");

    if (!cJSON_IsArray(ram)) {
        json_error("ram", ram);
        return 0;
    }

    state->ram_count = (size_t)cJSON_GetArraySize(ram);

    state->ram = calloc(state->ram_count, sizeof(*state->ram));

    if (state->ram_count && !state->ram)
        return 0;

    const cJSON *entry;
    size_t i = 0;

    cJSON_ArrayForEach(entry, ram) {
        if (!cJSON_IsArray(entry) || cJSON_GetArraySize(entry) != 2) {
            fprintf(stderr, "JSON ERROR: ram[%zu] is not a pair\n", i);
            return 0;
        }

        const cJSON *addr = cJSON_GetArrayItem(entry, 0);
        const cJSON *data = cJSON_GetArrayItem(entry, 1);

        if (!cJSON_IsNumber(addr)) {
            fprintf(stderr, "JSON ERROR: ram[%zu] address invalid\n", i);
            return 0;
        }

        if (!cJSON_IsNumber(data)) {
            fprintf(stderr, "JSON ERROR: ram[%zu] data invalid\n", i);
            return 0;
        }

        state->ram[i].addr = (uint16_t)addr->valueint;
        state->ram[i].data = (uint8_t)data->valueint;

        i++;
    }

    return 1;
}

static int parse_cycles(const cJSON *json, struct sm83_test *test) {
    if (!cJSON_IsArray(json))
        return 0;

    test->cycle_count = (size_t)cJSON_GetArraySize(json);

    test->cycles = calloc(test->cycle_count, sizeof(*test->cycles));

    if (test->cycle_count && !test->cycles)
        return 0;

    const cJSON *entry;
    size_t i = 0;

    cJSON_ArrayForEach(entry, json) {
        if (!cJSON_IsArray(entry) || cJSON_GetArraySize(entry) != 3)
            return 0;

        const cJSON *addr = cJSON_GetArrayItem(entry, 0);
        const cJSON *data = cJSON_GetArrayItem(entry, 1);
        const cJSON *mode = cJSON_GetArrayItem(entry, 2);

        if (cJSON_IsNull(addr)) {
            test->cycles[i].has_addr = 0;
        } else if (cJSON_IsNumber(addr)) {
            test->cycles[i].addr = (uint16_t)addr->valueint;
            test->cycles[i].has_addr = 1;
        } else {
            return 0;
        }

        if (cJSON_IsNull(data)) {
            test->cycles[i].has_data = 0;
        } else if (cJSON_IsNumber(data)) {
            test->cycles[i].data = (uint8_t)data->valueint;
            test->cycles[i].has_data = 1;
        } else {
            return 0;
        }

        test->cycles[i].addr = (uint16_t)addr->valueint;
        test->cycles[i].data = (uint8_t)data->valueint;

        snprintf(test->cycles[i].mode, sizeof(test->cycles[i].mode), "%s",
                 mode->valuestring);

        i++;
    }

    return 1;
}

static int parse_test(const cJSON *json, struct sm83_test *test) {
    const cJSON *item;

    item = cJSON_GetObjectItemCaseSensitive(json, "name");

    if (!cJSON_IsString(item))
        return 0;

    test->name = malloc(strlen(item->valuestring) + 1);
    strcpy(test->name, item->valuestring);

    if (!test->name)
        return 0;

    const cJSON *initial = cJSON_GetObjectItemCaseSensitive(json, "initial");

    const cJSON *final = cJSON_GetObjectItemCaseSensitive(json, "final");

    const cJSON *cycles = cJSON_GetObjectItemCaseSensitive(json, "cycles");

    if (!cJSON_IsObject(initial) || !parse_state(initial, &test->initial)) {
        fprintf(stderr, "%s: Failed to parse initial state\n", test->name);
        return 0;
    }

    if (!cJSON_IsObject(final) || !parse_state(final, &test->final)) {
        fprintf(stderr, "%s: Failed to parse final state\n", test->name);
        return 0;
    }

    if (!parse_cycles(cycles, test)) {
        fprintf(stderr, "%s: Failed to parse cycles\n", test->name);
        return 0;
    }

    return 1;
}

void sm83_test_destroy(struct sm83_test *test) {
    free(test->name);

    free(test->initial.ram);
    free(test->final.ram);

    free(test->cycles);

    memset(test, 0, sizeof(*test));
}

int sm83_load_tests(const char *filename) {
    char *buffer = read_file(filename);
    size_t pass = 0;
    size_t fail = 0;

    if (!buffer)
        return 0;

    cJSON *root = cJSON_Parse(buffer);

    free(buffer);

    if (!cJSON_IsArray(root)) {
        cJSON_Delete(root);
        return 0;
    }

    // size_t count = (size_t)cJSON_GetArraySize(root);

    // printf("Loaded %ld tests from %s\n", count, filename);

    const cJSON *item;

    cJSON_ArrayForEach(item, root) {
        struct sm83_test test = {0};

        if (!parse_test(item, &test)) {
            fprintf(stderr, "Failed to parse test case\n");

            sm83_test_destroy(&test);
            cJSON_Delete(root);

            return 0;
        }

        if (execute_test(&test)) {
            pass++;
        } else {
            fail++;
        }
        // Implement timing tests

        sm83_test_destroy(&test);
    }

    sm83_report_opcode(filename, pass, fail);

    cJSON_Delete(root);

    return 1;
}

static int execute_test(struct sm83_test *test) {
    struct atboy_system system = {0};

    char buf[4096] = {0};

    int fail = 0;

    /* 1. Initialize CPU registers */
    system.cpu.regs.pc = test->initial.pc;
    system.cpu.regs.sp = test->initial.sp;

    system.cpu.regs.a = test->initial.a;
    system.cpu.regs.b = test->initial.b;
    system.cpu.regs.c = test->initial.c;
    system.cpu.regs.d = test->initial.d;
    system.cpu.regs.e = test->initial.e;
    system.cpu.regs.f = test->initial.f;
    system.cpu.regs.h = test->initial.h;
    system.cpu.regs.l = test->initial.l;
    system.cpu.regs.ime = test->initial.ime;
    system.bus.A = 0xFFFF;
    system.bus.D = test->initial.ie;
    atboy_write_u8(&system.bus);

    /* 2. Initialize RAM */
    for (size_t i = 0; i < test->initial.ram_count; i++) {
        system.bus.A = test->initial.ram[i].addr;
        system.bus.D = test->initial.ram[i].data;
        atboy_write_u8(&system.bus);
    }

    /* 3. Execute instruction */
    atboy_step(&system);

    /* 4. Compare final CPU state */
    if (system.cpu.regs.pc != test->final.pc) {
        snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                 "Expected pc[$%04x], Found pc[$%04x]\n", test->final.pc,
                 system.cpu.regs.pc);
        fail = 1;
    }
    if (system.cpu.regs.sp != test->final.sp) {
        snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                 "Expected sp[$%04x], Found sp[$%04x]\n", test->final.sp,
                 system.cpu.regs.sp);
        fail = 1;
    }

    if (system.cpu.regs.a != test->final.a) {
        snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                 "Expected a[$%02x], Found a[$%02x]\n", test->final.a,
                 system.cpu.regs.a);
        fail = 1;
    }
    if (system.cpu.regs.b != test->final.b) {
        snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                 "Expected b[$%02x], Found b[$%02x]\n", test->final.b,
                 system.cpu.regs.b);
        fail = 1;
    }
    if (system.cpu.regs.c != test->final.c) {
        snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                 "Expected c[$%02x], Found c[$%02x]\n", test->final.c,
                 system.cpu.regs.c);
        fail = 1;
    }
    if (system.cpu.regs.d != test->final.d) {
        snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                 "Expected d[$%02x], Found d[$%02x]\n", test->final.d,
                 system.cpu.regs.d);
        fail = 1;
    }
    if (system.cpu.regs.e != test->final.e) {
        snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                 "Expected e[$%02x], Found e[$%02x]\n", test->final.e,
                 system.cpu.regs.e);
        fail = 1;
    }
    if (system.cpu.regs.f != test->final.f) {
        snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                 "Expected f[$%02x], Found f[$%02x]\n", test->final.f,
                 system.cpu.regs.f);
        fail = 1;
    }
    if (system.cpu.regs.h != test->final.h) {
        snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                 "Expected h[$%02x], Found h[$%02x]\n", test->final.h,
                 system.cpu.regs.h);
        fail = 1;
    }
    if (system.cpu.regs.l != test->final.l) {
        snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                 "Expected l[$%02x], Found l[$%02x]\n", test->final.l,
                 system.cpu.regs.l);
        fail = 1;
    }

    if (system.cpu.regs.ime != test->final.ime) {
        snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                 "Exptected IME[%d], Found IME[%d]\n", test->final.ime,
                 system.cpu.regs.ime);
        fail = 1;
    }

    /* 5. Compare final RAM state */
    for (size_t i = 0; i < test->final.ram_count; i++) {
        system.bus.A = test->final.ram[i].addr;
        atboy_read_u8(&system.bus);
        if (system.bus.D != test->final.ram[i].data) {
            snprintf(&buf[strlen(buf)], sizeof(buf) - strlen(buf),
                     "Expected RAM[0x%04X; $%02x], Found RAM[0x%04X; $%02x]\n",
                     test->final.ram[i].addr, test->final.ram[i].data,
                     system.bus.A, system.bus.D);
            fail = 1;
        }
    }

    /* 6. Report failures */
    if (fail) {
        sm83_report_failure(test->name, buf);
        s_fail++;
    } else {
        s_pass++;
    }

    atboy_destroy(&system);

    return !fail;
}

static void json_error(const char *field, const cJSON *item) {
    char *value = item ? cJSON_PrintUnformatted(item) : NULL;

    fprintf(stderr, "JSON ERROR: %s: expected valid value, got %s\n", field,
            value ? value : "<missing>");

    free(value);
}

size_t sm83_tests_passed(void) { return s_pass; }

size_t sm83_tests_failed(void) { return s_fail; }
