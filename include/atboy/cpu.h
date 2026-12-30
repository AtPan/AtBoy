#ifndef _ATBOY_CPU_H
#define _ATBOY_CPU_H

#include <stdint.h>

#define ATBOY_ZERO_FLAG ((uint8_t)0x80u)
#define ATBOY_SUB_FLAG ((uint8_t)0x40u)
#define ATBOY_HCARRY_FLAG ((uint8_t)0x20u)
#define ATBOY_CARRY_FLAG ((uint8_t)0x10u)

#define ATBOY_INT_JPAD ((uint8_t)0x10u)
#define ATBOY_INT_SERIAL ((uint8_t)0x08u)
#define ATBOY_INT_TIMER ((uint8_t)0x04u)
#define ATBOY_INT_LCD ((uint8_t)0x02u)
#define ATBOY_INT_VBLANK ((uint8_t)0x01u)

#define HLREG(h, l)                                                            \
    union {                                                                    \
        struct {                                                               \
            uint8_t l;                                                         \
            uint8_t h;                                                         \
        };                                                                     \
        uint16_t h##l;                                                         \
    }

struct cpu {
    struct {
        HLREG(a, f);
        HLREG(b, c);
        HLREG(d, e);
        HLREG(h, l);

        uint16_t sp;
        uint16_t pc;

        uint8_t ime;
    } regs;
    int holdpc;
    uint16_t doubleint;
};

#endif
