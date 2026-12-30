#ifndef _ATBOY_SYSTEM_H
#define _ATBOY_SYSTEM_H

#include "atboy/bus.h"
#include "atboy/cpu.h"
#include "cart/cart.h"
#include "cart/header.h"
#include <stdint.h>

#ifndef NULL
#define NULL ((void *)0)
#endif

struct atboy_system {
    struct bus bus;
    uint8_t opcode;
    uint16_t args;
    int clock;
    struct cpu cpu;
    int stop;
    int halt;
    int holdhalt;
};

extern struct atboy_system *atboy_init(struct atboy_system *,
                                       const struct image_header *);
extern void atboy_destroy(struct atboy_system *);
extern void atboy_step(struct atboy_system *);

#endif
