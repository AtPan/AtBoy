#include "atboy/bus.h"
#include "cart/cart.h"
#include <stdint.h>
#include <string.h>

static uint8_t invalid = 0xff;
static uint8_t reserved = 0x01;

#ifdef ATBOY_TEST
static uint8_t flat[0x10000] = {0};

void __atboy_reset_flat(void) { memset(flat, 0, sizeof(flat)); }
#endif

static uint8_t *atboy_decode_maddress(struct bus *bus) {
#ifdef ATBOY_TEST
    return &flat[bus->A];
#else
    uint16_t addr = bus->A;
    uint8_t *target;
    if (addr <= ATBOY_ROM_BANK_00_END) {
        target = &bus->cart->rom_lower[addr];
    } else if (addr <= ATBOY_ROM_BANK_NN_END) {
        target = &bus->cart->rom_upper[addr & (ATBOY_ROM_BANK_SIZE - 1)];
    } else if (addr <= ATBOY_VRAM_END) {
        target = &bus->vram[addr & (ATBOY_RAM_BANK_SIZE - 1)];
    } else if (addr <= ATBOY_ERAM_END) {
        target = (bus->cart->ram && bus->cart->ram_enable)
                     ? &bus->cart->ram_select[addr & (ATBOY_RAM_BANK_SIZE - 1)]
                     : &invalid;
    } else if (addr <= ATBOY_WRAM_BANK_00_END) {
        target = &bus->wram[addr & 0xFFFUL];
    } else if (addr <= ATBOY_WRAM_BANK_NN_END) {
        target = &bus->wram[0x1000UL | (addr & 0xFFFUL)];
    } else if (addr <= ATBOY_ECHO_RAM_END) {
        target = &bus->wram[addr - ATBOY_ECHO_RAM_START];
    } else if (addr <= ATBOY_OAM_END) {
        target = (uint8_t *)((uintptr_t)bus->oam +
                             (uintptr_t)(addr - ATBOY_OAM_START));
    } else if (addr <= ATBOY_PROHIBITED_END) {
        target = &reserved;
    } else if (addr <= ATBOY_IO_END) {
        if (addr == 0xFF00UL) {
            target = &bus->ioregs.joypad_input;
        } else if (addr < 0xFF03UL) {
            target = (uint8_t *)((uintptr_t)&bus->ioregs.serial +
                                 (((uintptr_t)addr & 3) >> 1));
        } else if (addr >= 0xFF04UL && addr <= 0xFF07UL) {
            switch (addr) {
            case 0xFF04UL:
                target = (uint8_t *)&bus->ioregs.timer.DIV;
                break;
            case 0xFF05UL:
                target = (uint8_t *)&bus->ioregs.timer.TIMA;
                break;
            case 0xFF06UL:
                target = (uint8_t *)&bus->ioregs.timer.TMA;
                break;
            case 0xFF07UL:
                target = (uint8_t *)&bus->ioregs.timer.TAC;
                break;
            }
        } else if (addr == 0xFF0FUL) {
            target = &bus->ioregs.interrupts;
        } else if (addr >= 0xFF10UL && addr <= 0xFF26) {
            target = &bus->ioregs.audio[addr - 0xFF10UL];
        } else if (addr >= 0xFF30UL && addr <= 0xFF3F) {
            target = &bus->ioregs.wave_pattern[addr & 0xFUL];
        } else if (addr == 0xFF46UL) {
            target = &bus->ioregs.oam_dma_transfer;
        } else if (addr >= 0xFF40UL && addr <= 0xFF4B) {
            target = &bus->ioregs.lcd[addr & 0xFUL];
        } else if (addr == 0xFF50UL) {
            target = &bus->ioregs.boot_rom_mapping;
        } else {
            target = &invalid;
        }
    } else if (addr <= ATBOY_HRAM_END) {
        target = &bus->hram[addr - 0xFF80UL];
    } else {
        target = &bus->ie;
    }

    return target;
#endif
}

void atboy_read_u8(struct bus *bus) { bus->D = *atboy_decode_maddress(bus); }

void atboy_write_u8(struct bus *bus) {
    uint8_t *addr = atboy_decode_maddress(bus);
    if ((uintptr_t)addr == (uintptr_t)&invalid ||
        (uintptr_t)addr == (uintptr_t)&reserved)
        return;
    uint8_t v = bus->D;

#ifndef ATBOY_TEST

    /* MBC Reg Writes */
    if (bus->A < 0x8000UL) {
        if (bus->cart->write)
            bus->cart->write(bus->cart, bus->A, v);
        return;
    }

    /* Special write behaviors */
    switch (bus->A) {

    /* JOYPAD: lower nibble is read-only */
    case 0xFF00UL:
        v &= 0xF0;
        break;

    /* DIV: any write to DIV timer reg is a reset */
    case 0xFF04UL:
        v = 0;
        break;
    }

#endif

    *addr = v;
}
