#include "cart/header.h"
#include "include/cart/cart.h"
#include "include/cart/mbc.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

__attribute__((nonnull(1))) static struct cart *
create_mbc0(struct cart *crt, const struct image_header *ihead);
__attribute__((nonnull(1, 2))) static struct cart *
create_mbc1(struct cart *crt, const struct image_header *ihead);

static inline uint8_t *alloc_rom_banks(unsigned int banks) {
    return malloc(banks * sizeof(mem_bank16k));
}
static inline uint8_t *alloc_ram_banks(unsigned int banks) {
    return malloc(banks * sizeof(mem_bank8k));
}

__attribute__((nonnull(1, 2))) struct cart *
atboy_create_cart(struct cart *restrict cart,
                  const struct image_header *restrict ihead) {

    switch (ihead->cart) {
    case CART_MBC0:
        return create_mbc0(cart, ihead);
        break;
    case CART_MBC1:
    case CART_MBC1_RAM:
    case CART_MBC1_RAM_BAT:
        return create_mbc1(cart, ihead);
        break;
    default:
        return NULL;
        break;
    }

    return cart;
}

static struct cart *create_mbc0(struct cart *restrict crt,
                                const struct image_header *restrict ihead) {
    uint8_t *rom = alloc_rom_banks(2);
    if (!rom)
        return NULL;

    unsigned int rambank = ihead->ram_size == 2 ? 1 : 0;
    uint8_t *ram = NULL;
    if (ihead->ram_size == 2 && (ram = alloc_ram_banks(1)) == NULL) {
        free(rom);
        return NULL;
    }

    *crt = (struct cart){
        .mbc = MBCTYPE_NONE,

        .rom = rom,
        .rom_lower = rom,
        .rom_upper = &rom[sizeof(mem_bank16k)],
        .romn = 2,
        .rom_bank = 0,

        .ram_bank_as_rom = 0,
        .ram_enable = 0,
        .ram = ram,
        .ram_select = ram,
        .ramn = rambank,
        .ram_bank = 0,

        .address_mode = 0,
        .write = NULL,
    };

    return crt;
}

static struct cart *create_mbc1(struct cart *cart,
                                const struct image_header *ihead) {

    if (ihead->rom_size > 6 || ihead->ram_size > 3)
        return NULL;

    /* 0000 0010 */
    /* 0100 0000 */
    unsigned int rom_banks = 2U << ihead->rom_size;
    unsigned int ram_banks;

    switch (ihead->ram_size) {
    case 0:
    case 1:
        ram_banks = 0;
        break;
    case 2:
        ram_banks = 1;
        break;
    case 3:
        ram_banks = ihead->rom_size < 5 ? 4 : 1;
        break;
        /*
        case 4:
            ram_banks = 16;
            break;
        case 5:
            ram_banks = 8;
            break;
        */
    }

    uint8_t *rom = alloc_rom_banks(rom_banks);
    if (!rom)
        return NULL;

    uint8_t *ram;
    if (ram_banks) {
        ram = alloc_ram_banks(ram_banks);
        if (!ram) {
            free(rom);
            return NULL;
        }
    } else {
        ram = NULL;
    }

    *cart = (struct cart){
        .mbc = MBCTYPE_MBC1,

        .rom = rom,
        .rom_lower = rom,
        .rom_upper = &rom[sizeof(mem_bank16k)],
        .romn = rom_banks,
        .rom_bank = 1,

        .ram_bank_as_rom = rom_banks >= 5,
        .ram_enable = 0,
        .ram = ram,
        .ram_select = ram,
        .ramn = ram_banks,
        .ram_bank = 0,

        .address_mode = 0,
        .write = atboy_cart_write_one,
    };

    return cart;
}
