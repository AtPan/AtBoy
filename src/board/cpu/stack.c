#include "atboy/cpu.h"
#include "atboy/system.h"

void atboy_push8(struct atboy_system *atboy, uint8_t n) {
    atboy->bus.A = atboy->cpu.regs.sp;
    atboy->bus.D = n;
    atboy_write_u8(&atboy->bus);
    atboy->cpu.regs.sp--;
}

void atboy_pop8(struct atboy_system *atboy) {
    atboy->bus.A = atboy->cpu.regs.sp;
    atboy_read_u8(&atboy->bus);
    atboy->cpu.regs.sp++;
}

void atboy_jump(struct atboy_system *atboy) {
    uint8_t jump = (uint8_t)(atboy->args & 0x00ff);
    uint16_t pc = atboy->cpu.regs.pc;
    if (jump & 0x80) {
        jump = ~jump;
        jump++;
        pc -= jump;
    } else {
        pc += jump;
    }
    atboy->cpu.regs.pc = pc;
}
