#include "atboy/cpu.h"
#include "atboy/opcode.h"
#include "atboy/system.h"

void atboy_rlca(struct atboy_system *atboy) {
    uint16_t a = atboy->cpu.regs.a;
    a = (uint16_t)(a << 1);
    a |= (a >> 8);
    atboy->cpu.regs.a = (uint8_t)(a & 0x00ff);
    atboy->cpu.regs.f = (a & 1) ? ATBOY_CARRY_FLAG : 0;
}

void atboy_rrca(struct atboy_system *atboy) {
    uint16_t a = atboy->cpu.regs.a;
    uint8_t c = a & 1;
    a |= (uint16_t)(c << 8);
    a = (uint16_t)(a >> 1);

    atboy->cpu.regs.f = (uint8_t)(c << 4);
    atboy->cpu.regs.a = (uint8_t)(a & 0x00ff);
}

void atboy_rla(struct atboy_system *atboy) {
    uint8_t a = atboy->cpu.regs.a;
    uint8_t res;
    uint8_t c = atboy->cpu.regs.f & ATBOY_CARRY_FLAG;

    res = (uint8_t)(a << 1) | (uint8_t)(c >> 4);

    atboy->cpu.regs.a = res;
    atboy->cpu.regs.f = (uint8_t)((a & 0x80) >> 3);
}

void atboy_rra(struct atboy_system *atboy) {
    uint8_t a = atboy->cpu.regs.a;
    uint8_t res;
    uint8_t c = atboy->cpu.regs.f & ATBOY_CARRY_FLAG;

    res = (uint8_t)(a >> 1) | (uint8_t)(c << 3);

    atboy->cpu.regs.a = res;
    atboy->cpu.regs.f = (uint8_t)((a & 0x01) << 4);
}

void atboy_daa(struct atboy_system *atboy) {
    uint8_t adj = 0;
    uint8_t a = atboy->cpu.regs.a;
    uint16_t res;
    uint8_t f = atboy->cpu.regs.f & (ATBOY_SUB_FLAG | ATBOY_CARRY_FLAG);

    if (atboy->cpu.regs.f & ATBOY_SUB_FLAG) {
        if (atboy->cpu.regs.f & ATBOY_HCARRY_FLAG) {
            adj += 0x06;
        }
        if (atboy->cpu.regs.f & ATBOY_CARRY_FLAG) {
            adj += 0x60;
        }
        res = a - adj;
    } else {
        if ((atboy->cpu.regs.f & ATBOY_HCARRY_FLAG) || (a & 0x0F) > 9) {
            adj += 0x06;
        }
        if ((atboy->cpu.regs.f & ATBOY_CARRY_FLAG) || a > 0x99) {
            adj += 0x60;
            f |= ATBOY_CARRY_FLAG;
        }
        res = a + adj;
    }

    if ((uint8_t)(res & 0x00ffu) == 0) {
        f |= ATBOY_ZERO_FLAG;
    }
    if (res > 0x00ffu) {
        f |= ATBOY_CARRY_FLAG;
    }

    atboy->cpu.regs.f = f;
    atboy->cpu.regs.a = (uint8_t)(res & 0x00ffu);
}
