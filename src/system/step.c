#include "atboy/opcode.h"
#include "atboy/system.h"

extern void atboy_process_interrupts(struct atboy_system *atboy);

static inline int is_int_pending(struct atboy_system *atboy) {
    return (atboy->bus.ie & atboy->bus.ioregs.interrupts);
}

void atboy_step(struct atboy_system *atboy) {
    if (atboy->stop ||
        (atboy->halt && (!atboy->cpu.regs.ime || is_int_pending(atboy)))) {
        return;
    }

    atboy_process_interrupts(atboy);
    atboy_read_opcode(atboy);
    atboy_execute_opcode(atboy);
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
