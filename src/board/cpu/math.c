#include "atboy/cpu.h"
#include "atboy/opcode.h"
#include "atboy/system.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static inline uint8_t get_r8_from_code(struct atboy_system *atboy,
                                       enum r8code r8) {
    uint8_t sval = 0xff;
    switch (r8) {
    case RCODE_B:
        sval = atboy->cpu.regs.b;
        break;
    case RCODE_C:
        sval = atboy->cpu.regs.c;
        break;
    case RCODE_D:
        sval = atboy->cpu.regs.d;
        break;
    case RCODE_E:
        sval = atboy->cpu.regs.e;
        break;
    case RCODE_H:
        sval = atboy->cpu.regs.h;
        break;
    case RCODE_L:
        sval = atboy->cpu.regs.l;
        break;
    case RCODE_HLIND:
        atboy->bus.A = atboy->cpu.regs.hl;
        atboy_read_u8(&atboy->bus);
        sval = atboy->bus.D;
        break;
    case RCODE_A:
        sval = atboy->cpu.regs.a;
        break;
    default:
        break;
    }
    return sval;
}

static inline uint8_t *get_r8_from_r16code(struct atboy_system *atboy,
                                           enum r16code code, int high,
                                           int *ind) {
    uint8_t *target;
    switch (code) {
    case RRCODE_BC:
        target = high ? &atboy->cpu.regs.c : &atboy->cpu.regs.b;
        break;
    case RRCODE_DE:
        target = high ? &atboy->cpu.regs.e : &atboy->cpu.regs.d;
        break;
    case RRCODE_HL:
        target = high ? &atboy->cpu.regs.l : &atboy->cpu.regs.h;
        break;
    case RRCODE_SP:
        if (high) {
            target = &atboy->cpu.regs.a;
        } else {
            atboy->bus.A = atboy->cpu.regs.hl;
            atboy_read_u8(&atboy->bus);
            target = &atboy->bus.D;
            *ind = 1;
        }
        break;
    default:
        fprintf(stderr, "INVALID R16CODE: %d\n", code);
        abort();
    }
    return target;
}

void atboy_add_r8(struct atboy_system *atboy, enum r8code dst) {
    uint8_t sval = get_r8_from_code(atboy, dst);

    uint8_t a = atboy->cpu.regs.a;
    uint16_t res = a + sval;

    atboy->cpu.regs.a = (uint8_t)(res & 0x00ffu);

    uint8_t f = 0;

    if (atboy->cpu.regs.a == 0) {
        f |= ATBOY_ZERO_FLAG;
    }
    if (res > 0x00ffu) {
        f |= ATBOY_CARRY_FLAG;
    }
    if ((a & 0x0f) + (sval & 0x0f) > (res & 0x0f)) {
        f |= ATBOY_HCARRY_FLAG;
    }

    atboy->cpu.regs.f = f;
}

void atboy_add_carry_r8(struct atboy_system *atboy, enum r8code dst) {
    uint8_t sval = get_r8_from_code(atboy, dst);

    uint8_t a = atboy->cpu.regs.a;
    uint16_t res =
        (uint16_t)(a + sval + (atboy->cpu.regs.f & ATBOY_CARRY_FLAG ? 1 : 0));

    atboy->cpu.regs.a = (uint8_t)(res & 0x00ffu);

    uint8_t f = 0;

    if (atboy->cpu.regs.a == 0) {
        f |= ATBOY_ZERO_FLAG;
    }
    if (res > 0x00ffu) {
        f |= ATBOY_CARRY_FLAG;
    }
    if ((a & 0x0f) + (sval & 0x0f) > (res & 0x0f)) {
        f |= ATBOY_HCARRY_FLAG;
    }

    atboy->cpu.regs.f = f;
}

void atboy_sub_r8(struct atboy_system *atboy, enum r8code dst) {
    uint8_t sval = get_r8_from_code(atboy, dst);

    uint8_t a = atboy->cpu.regs.a;
    uint16_t res = a - sval;

    atboy->cpu.regs.a = (uint8_t)(res & 0x00ffu);

    uint8_t f = 0;

    if (atboy->cpu.regs.a == 0) {
        f |= ATBOY_ZERO_FLAG;
    }
    if (a < sval) {
        f |= ATBOY_CARRY_FLAG;
    }
    if ((a & 0x0f) - (sval & 0x0f) < (res & 0x0f)) {
        f |= ATBOY_HCARRY_FLAG;
    }
    f |= ATBOY_SUB_FLAG;

    atboy->cpu.regs.f = f;
}

void atboy_sub_carry_r8(struct atboy_system *atboy, enum r8code src) {
    uint8_t sval = get_r8_from_code(atboy, src);

    uint8_t a = atboy->cpu.regs.a;
    uint16_t rhs = (uint16_t)sval +
                   (uint16_t)((atboy->cpu.regs.f & ATBOY_CARRY_FLAG) >> 4);
    uint16_t res = a - rhs;

    atboy->cpu.regs.a = (uint8_t)(res & 0x00ffu);

    uint8_t f = ATBOY_SUB_FLAG;
    if (atboy->cpu.regs.a == 0) {
        f |= ATBOY_ZERO_FLAG;
    }
    if (res & 0xFF00u) {
        f |= ATBOY_CARRY_FLAG;
    }
    if ((a & 0x0f) - (sval & 0x0f) < (res & 0x0f)) {
        f |= ATBOY_HCARRY_FLAG;
    }

    atboy->cpu.regs.f = f;
}

void atboy_and_r8(struct atboy_system *atboy, enum r8code dst) {
    uint8_t sval = get_r8_from_code(atboy, dst);
    uint8_t a = atboy->cpu.regs.a & sval;
    uint8_t f = 0;

    if (a == 0) {
        f |= ATBOY_ZERO_FLAG;
    }
    f |= ATBOY_HCARRY_FLAG;

    atboy->cpu.regs.f = f;
    atboy->cpu.regs.a = a;
}

void atboy_xor_r8(struct atboy_system *atboy, enum r8code dst) {
    uint8_t sval = get_r8_from_code(atboy, dst);
    uint8_t a = atboy->cpu.regs.a ^ sval;
    uint8_t f = 0;

    if (a == 0) {
        f |= ATBOY_ZERO_FLAG;
    }

    atboy->cpu.regs.f = f;
    atboy->cpu.regs.a = a;
}

void atboy_or_r8(struct atboy_system *atboy, enum r8code dst) {
    uint8_t sval = get_r8_from_code(atboy, dst);
    uint8_t a = atboy->cpu.regs.a | sval;
    uint8_t f = 0;

    if (a == 0) {
        f |= ATBOY_ZERO_FLAG;
    }

    atboy->cpu.regs.f = f;
    atboy->cpu.regs.a = a;
}

void atboy_cp_r8(struct atboy_system *atboy, enum r8code dst) {
    uint8_t a = atboy->cpu.regs.a;
    atboy_sub_r8(atboy, dst);
    atboy->cpu.regs.a = a;
}

void atboy_add_r16(struct atboy_system *atboy, enum r16code src) {
    uint16_t val;
    uint32_t res;
    switch (src) {
    case RRCODE_BC:
        val = atboy->cpu.regs.bc;
        break;
    case RRCODE_DE:
        val = atboy->cpu.regs.de;
        break;
    case RRCODE_HL:
        val = atboy->cpu.regs.hl;
        break;
    case RRCODE_SP:
        val = atboy->cpu.regs.sp;
        break;
    default:
        return;
    }
    uint16_t hl = atboy->cpu.regs.hl;
    uint8_t f = atboy->cpu.regs.f & ATBOY_ZERO_FLAG;

    res = hl + val;
    if (res & 0x10000) {
        f |= ATBOY_CARRY_FLAG;
    }
    if ((hl & 0x0fff) + (val & 0x0fff) >= 0x1000) {
        f |= ATBOY_HCARRY_FLAG;
    }

    atboy->cpu.regs.f = f;
    atboy->cpu.regs.hl = (uint16_t)(res & 0xffffu);
}

void atboy_inc_r16(struct atboy_system *atboy, enum r16code dst) {
    switch (dst) {
    case RRCODE_BC:
        atboy->cpu.regs.bc++;
        break;
    case RRCODE_DE:
        atboy->cpu.regs.de++;
        break;
    case RRCODE_HL:
        atboy->cpu.regs.hl++;
        break;
    case RRCODE_SP:
        atboy->cpu.regs.sp++;
        break;
    default:
        return;
    }
}

void atboy_dec_r16(struct atboy_system *atboy, enum r16code dst) {
    switch (dst) {
    case RRCODE_BC:
        atboy->cpu.regs.bc--;
        break;
    case RRCODE_DE:
        atboy->cpu.regs.de--;
        break;
    case RRCODE_HL:
        atboy->cpu.regs.hl--;
        break;
    case RRCODE_SP:
        atboy->cpu.regs.sp--;
        break;
    default:
        return;
    }
}

void atboy_inc_r8(struct atboy_system *atboy, enum r16code dst, int high) {
    uint8_t *target;
    int ind = 0;

    target = get_r8_from_r16code(atboy, dst, high, &ind);

    uint8_t f = atboy->cpu.regs.f & ATBOY_CARRY_FLAG;
    uint8_t old = *target;
    if ((old & 0x0f) == 0x0f) {
        f |= ATBOY_HCARRY_FLAG;
    }
    if (old == 0xff) {
        *target = 0;
        f |= ATBOY_ZERO_FLAG;
    } else {
        *target = old + 1;
    }

    atboy->cpu.regs.f = f;

    if (ind)
        atboy_write_u8(&atboy->bus);
}

void atboy_dec_r8(struct atboy_system *atboy, enum r16code dst, int high) {
    uint8_t *target;
    int ind = 0;

    target = get_r8_from_r16code(atboy, dst, high, &ind);

    uint8_t f = ATBOY_SUB_FLAG | (atboy->cpu.regs.f & ATBOY_CARRY_FLAG);
    uint8_t old = *target;
    if ((old & 0x0f) == 0x00) {
        f |= ATBOY_HCARRY_FLAG;
    }
    if (old == 0x01) {
        *target = 0;
        f |= ATBOY_ZERO_FLAG;
    } else {
        *target = old - 1;
    }

    atboy->cpu.regs.f = f;

    if (ind)
        atboy_write_u8(&atboy->bus);
}
