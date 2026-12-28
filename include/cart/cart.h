#ifndef _CART_CART_H
#define _CART_CART_H

#include <stdint.h>

#define ATBOY_ROM_BANK_SIZE 0x4000UL
#define ATBOY_RAM_BANK_SIZE 0x2000UL

typedef uint8_t mem_bank16k[ATBOY_ROM_BANK_SIZE]; /* 16 KiB */
typedef uint8_t mem_bank8k[ATBOY_RAM_BANK_SIZE];  /* 8 KiB */

enum mbctype {
    MBCTYPE_NONE = 0,
    MBCTYPE_MBC1 = 1,
};

struct cart {
    enum mbctype mbc;

    uint8_t *rom;
    uint8_t *rom_lower;
    uint8_t *rom_upper;
    unsigned int romn; /* In banks */
    unsigned int rom_bank;

    int ram_bank_as_rom;
    int ram_enable;
    uint8_t *ram;
    uint8_t *ram_select;
    unsigned int ramn; /* In banks */
    unsigned int ram_bank;

    int address_mode;
    void (*write)(struct cart *cart, uint16_t a, uint8_t v);
};

extern void atboy_cart_write_one(struct cart *cart, uint16_t addr, uint8_t val);

#endif
