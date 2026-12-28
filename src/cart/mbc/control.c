#include "cart/cart.h"
#include <stdio.h>

#define RAM_ENABLE_MASK (0x0Fu)
#define RAM_ENABLE_VAL (0x0Au)

static void one_switch_rom_banks(struct cart *cart) {
    unsigned int bank = cart->rom_bank;

    if (cart->ram_bank_as_rom) {       /* Can ROM use RAM select */
        bank |= (cart->ram_bank << 5); /* Build final ROM bank select */
    }

    bank &= (cart->romn - 1); /* Mask to available ROM banks */
    cart->rom_upper = &cart->rom[sizeof(mem_bank16k) * bank];

    /* If not in Mode 1, remove 2-bit RAM select */
    // This is always block 0
    if (!cart->address_mode) {
        cart->rom_lower = cart->rom;
    } else {
        cart->rom_lower = &cart->rom[sizeof(mem_bank16k) * bank];
    }
}

static void one_switch_ram_banks(struct cart *cart) {
    unsigned int bank = cart->ram_bank;
    if (!cart->ram_bank_as_rom) {
        if (!cart->address_mode)
            bank = 0;
        bank &= (cart->ramn - 1);
        cart->ram_select = &cart->ram[sizeof(mem_bank8k) * bank];
    }
}

void atboy_cart_write_one(struct cart *cart, uint16_t addr, uint8_t val) {
    /* rom bank - 5 bits */
    /* ram bank - 2 bits */

    /* RAM Enable */
    if (addr <= 0x1FFFUL) {
        cart->ram_enable = (val & RAM_ENABLE_MASK) == RAM_ENABLE_VAL;
    }
    /* ROM Select */
    else if (addr <= 0x3FFFUL) {
        val &= 0x1F;  /* Lower 5 bits only */
        if (val == 0) /* Compare whole 5 bit register to 0 */
            val = 1;  /* Select bank 1 otherwise */
        cart->rom_bank = val;

        one_switch_rom_banks(cart);
    }
    /* RAM Select */
    else if (addr <= 0x5FFFUL) {
        val &= 3; /* Lower 2 bits only */
        cart->ram_bank = val;

        one_switch_rom_banks(cart);
        if (!cart->ram_bank_as_rom) {
            one_switch_ram_banks(cart);
        }
    }
    /* Mode Select */
    else if (addr <= 0x7FFFUL) {
        val &= 1;
        cart->address_mode = val;
        one_switch_rom_banks(cart);
        one_switch_ram_banks(cart);
    }
}
