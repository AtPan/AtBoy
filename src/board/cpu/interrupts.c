#include "atboy/cpu.h"
#include "atboy/opcode.h"
#include "atboy/system.h"
#include <stdio.h>
#include <stdlib.h>

#define MAX_IE_DEPTH 15

void atboy_process_interrupts(struct atboy_system *atboy) {
    /*
     * Recursive interrupt handling is available, as a user can write to the IF
     * flag. This means, a custom IRQ can reset its flag, re-enable the IME bit,
     * and reforce the same IRQ response immediately.
     *
     * For example:
     *
     * ....
     * $0100         | NOP              ; Entry Point of ROM
     * $0101 - $0103 | JP $2000         ; Jump to 0x2000
     * ...
     * $2000 - $2003 | LD HL, $FF0F     ; Load IF register address into HL
     * $2004 - $2005 | LD [HL], $10     ; Manually set Joypad Interrupt
     * $2006         | EI               ; Enable Interrupts, forcing joypad IRQ
     * ....
     * $0060 - $0061 | LD [HL] $10      ; Re-enable joypad interrupt
     * $0062         | EI               ; Force a re-jump to 0x0060
     * ....
     *
     * Because each interrupt pushes PC to the stack, as a normal call would,
     * it is possible to perform a stack exhaustion and force a crash. On a DMG,
     * it sucks, but you turn it off and don't play the stupid crashing game
     * again. On an emulator, it is stack overflow SEASON!
     *
     * This is a manual check to ensure that, no matter what, a death spiral
     * cannot occur by a faulty/malicious ROM.
     */
    static int depth = 0;

    if (depth >= MAX_IE_DEPTH) {
        fprintf(stderr, "FATAL: GB ROM Recursive IE Calls %d\n", depth);
        abort();
    }

    /* No interrupts are being processed */
    if (!atboy->cpu.regs.ime)
        return;

    /* From https://gbdev.io/pandocs/halt.html#halt-bug:
     *
     * But, if the halt is immediately followed by a jump to elsewhere, then the
     * behaviour will be slightly different; this is possible in only one of two
     * ways:
     *
     * The halt comes immediately after a ei instruction (whose effect is
     * typically delayed by one instruction, hence IME still being zero for the
     * halt): the interrupt is serviced and the handler called, but the
     * interrupt returns to the halt, which is executed again, and thus waits
     * for another interrupt.
     */
    if (atboy->halt) {
        atboy->halt = atboy->holdhalt;
        atboy->holdhalt = 0;
    }

    depth++;
    uint8_t *IF = &atboy->bus.ioregs.interrupts;
    uint8_t IE = atboy->bus.ie;
    uint16_t PC = atboy->cpu.regs.pc;

    /* Hardcoded interrupt addresses */
    static const uint16_t handles[] = {0x0040, 0x0048, 0x0050, 0x0058, 0x0060};

    /* Loop through all 5 available interrupts */
    for (uint8_t i = 0; i < 5; i++) {

        /* If interrupt is requested... */
        if (((uint8_t)(1 << i)) & *IF & IE) {

            /* Disable it, and all global interrupts */
            *IF &= (uint8_t) ~(1 << i);
            atboy->cpu.regs.ime = 0;

            /* Setup handler, and call */
            atboy->args = handles[i];
            atboy_call(atboy);

            /* Step through execution until PC matches pre-call, indicating
             * return */
            while (atboy->cpu.regs.pc != PC) {
                atboy_step(atboy);
            }

            atboy->cpu.regs.ime = 1;
        }
    }

    depth--;
}
