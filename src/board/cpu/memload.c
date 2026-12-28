#include "atboy/cpu.h"
#include "atboy/opcode.h"
#include "atboy/system.h"
#include <stdio.h>

void atboy_write_r8_r8(struct atboy_system *atboy, enum r8code src,
                       enum r8code dst) {
    if (src == dst && src == RCODE_HLIND) {
        atboy->halt = 1;
        // printf("Opcode HALT (%02X) Not fully implemented! %s\n", 0x76,
        // __func__);
        return;
    }

    uint8_t sval;
    switch (src) {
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
        return;
    }

    switch (dst) {
    case RCODE_B:
        atboy->cpu.regs.b = sval;
        break;
    case RCODE_C:
        atboy->cpu.regs.c = sval;
        break;
    case RCODE_D:
        atboy->cpu.regs.d = sval;
        break;
    case RCODE_E:
        atboy->cpu.regs.e = sval;
        break;
    case RCODE_H:
        atboy->cpu.regs.h = sval;
        break;
    case RCODE_L:
        atboy->cpu.regs.l = sval;
        break;
    case RCODE_HLIND:
        atboy->bus.A = atboy->cpu.regs.hl;
        atboy->bus.D = sval;
        atboy_write_u8(&atboy->bus);
        break;
    case RCODE_A:
        atboy->cpu.regs.a = sval;
        break;
    default:
        return;
    }
}

void atboy_write_r16_i16(struct atboy_system *atboy, enum r16code dst) {
    uint16_t *target;
    switch (dst) {
    case RRCODE_BC:
        target = &atboy->cpu.regs.bc;
        break;
    case RRCODE_DE:
        target = &atboy->cpu.regs.de;
        break;
    case RRCODE_HL:
        target = &atboy->cpu.regs.hl;
        break;
    case RRCODE_SP:
        target = &atboy->cpu.regs.sp;
        break;
    default:
        return;
    }
    *target = atboy->args;
}

void atboy_write_ind16(struct atboy_system *atboy, enum r16code dst) {
    uint16_t target;
    switch (dst) {
    case RRCODE_BC:
        target = atboy->cpu.regs.bc;
        break;
    case RRCODE_DE:
        target = atboy->cpu.regs.de;
        break;
    case RRCODE_HL:
        target = atboy->cpu.regs.hl++;
        break;
    case RRCODE_SP:
        target = atboy->cpu.regs.hl--;
        break;
    default:
        return;
    }
    atboy->bus.A = target;
    atboy->bus.D = atboy->cpu.regs.a;
    atboy_write_u8(&atboy->bus);
}

void atboy_write_r8_i8(struct atboy_system *atboy, enum r16code dst, int high) {
    uint8_t *target;
    switch (dst) {
    case RRCODE_BC:
        target = high ? &atboy->cpu.regs.c : &atboy->cpu.regs.b;
        break;
    case RRCODE_DE:
        target = high ? &atboy->cpu.regs.e : &atboy->cpu.regs.d;
        break;
    case RRCODE_HL:
        target = high ? &atboy->cpu.regs.h : &atboy->cpu.regs.l;
        break;
    case RRCODE_SP:
        if (high) {
            target = &atboy->cpu.regs.a;
        } else {
            atboy->bus.A = atboy->cpu.regs.hl;
            atboy->bus.D = (uint8_t)atboy->args;
            atboy_write_u8(&atboy->bus);
            return;
        }
        break;
    default:
        return;
    }

    *target = (uint8_t)(atboy->args & 0x00ff);
}

void atboy_load_ind16(struct atboy_system *atboy, enum r16code dst) {
    uint16_t target;
    switch (dst) {
    case RRCODE_BC:
        target = atboy->cpu.regs.bc;
        break;
    case RRCODE_DE:
        target = atboy->cpu.regs.de;
        break;
    case RRCODE_HL:
        target = atboy->cpu.regs.hl++;
        break;
    case RRCODE_SP:
        target = atboy->cpu.regs.hl--;
        break;
    default:
        return;
    }
    atboy->bus.A = target;
    atboy_read_u8(&atboy->bus);
    atboy->cpu.regs.a = atboy->bus.D;
}
