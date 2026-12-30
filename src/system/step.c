#include "atboy/cpu.h"
#include "atboy/opcode.h"
#include "atboy/system.h"

#define MHZ (1048576)
#define DIVHZ (16384)
#define DIVPERM (MHZ / DIVHZ)

extern void atboy_process_interrupts(struct atboy_system *atboy);

static inline int is_int_pending(struct atboy_system *atboy) {
    return (atboy->bus.ie & atboy->bus.ioregs.interrupts);
}

static void inc_div(struct atboy_system *atboy, uint32_t old_m) {
    uint8_t div_m = (uint8_t)(atboy->div_m_step + atboy->m_cycles - old_m);
    if (div_m < DIVPERM) {
        atboy->div_m_step = (uint8_t)div_m;
    } else {
        atboy->div_m_step -= DIVPERM;
        if (atboy->bus.ioregs.timer.DIV == 0xff)
            atboy->bus.ioregs.timer.DIV = 0;
        else
            atboy->bus.ioregs.timer.DIV++;
    }
}

static void inc_tima(struct atboy_system *atboy, uint32_t old_m) {
    static const int tima_map[] = {8192, 524288, 131072, 32768};
    uint8_t clock = atboy->bus.ioregs.timer.TAC & 0x03;

    if (atboy->bus.ioregs.timer.TAC & 0x04) {
        uint8_t tima_m =
            (uint8_t)(atboy->tima_m_step + atboy->m_cycles - old_m);
        if (tima_m < (MHZ / tima_map[clock])) {
            atboy->tima_m_step = (uint8_t)tima_m;
        } else {
            atboy->tima_m_step -= MHZ / tima_map[clock];
            if (atboy->bus.ioregs.timer.TIMA == 0xff) {
                atboy->bus.ioregs.interrupts |= ATBOY_INT_TIMER;
                atboy->bus.ioregs.timer.TIMA = atboy->bus.ioregs.timer.TMA;
            } else
                atboy->bus.ioregs.timer.TIMA++;
        }
    }
}

void atboy_step(struct atboy_system *atboy) {
    if (atboy->stop ||
        (atboy->halt && (!atboy->cpu.regs.ime || is_int_pending(atboy)))) {
        return;
    }

    uint32_t old_m = atboy->m_cycles;

    atboy_process_interrupts(atboy);
    atboy_read_opcode(atboy);
    atboy_execute_opcode(atboy);

    /* Possible bug: If a TMA write is executed on the same M-cycle as the
     * content of TMA is transferred to TIMA due to a timer overflow, the old
     * value is transferred to TIMA. */
    inc_div(atboy, old_m);
    inc_tima(atboy, old_m);
}

void atboy_halt(struct atboy_system *atboy) {
    atboy->halt = 1;

    if (!atboy->cpu.regs.ime && is_int_pending(atboy)) {
        atboy->cpu.holdpc = 1;
        if (atboy->cpu.doubleint == atboy->cpu.regs.pc - 1)
            atboy->holdhalt = 1;
        else
            atboy->halt = 0;
    }
}
