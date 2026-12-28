#ifndef _ATBOY_BUS_H
#define _ATBOY_BUS_H

#include "atboy/oam.h"
#include "cart/cart.h"
#include <stdint.h>

#define JOYPAD_StartDown(u) ((uint8_t)(u)&0x08)
#define JOYPAD_SelectUp(u) ((uint8_t)(u)&0x04)
#define JOYPAD_BLeft(u) ((uint8_t)(u)&0x02)
#define JOYPAD_ARight(u) ((uint8_t)(u)&0x01)

#define ATBOY_VRAM_SIZE (0x2000UL)
#define ATBOY_WRAM_BSIZE (0x1000UL)
#define ATBOY_WRAM_DMG_SIZE (ATBOY_WRAM_BSIZE * 2)

#define ATBOY_ROM_BANK_00_START 0x0000u
#define ATBOY_ROM_BANK_00_END (ATBOY_ROM_BANK_SIZE - 1u)

#define ATBOY_ROM_BANK_NN_START (ATBOY_ROM_BANK_00_END + 1u)
#define ATBOY_ROM_BANK_NN_END                                                  \
    (ATBOY_ROM_BANK_NN_START + ATBOY_ROM_BANK_SIZE - 1u)

#define ATBOY_VRAM_START (ATBOY_ROM_BANK_NN_END + 1u)
#define ATBOY_VRAM_END 0x9FFFu

/* ==========================================
 * External RAM
 * ========================================== */

#define ATBOY_ERAM_START (ATBOY_VRAM_END + 1u)
#define ATBOY_ERAM_END 0xBFFFu

/* ==========================================
 * Work RAM
 * ========================================== */

#define ATBOY_WRAM_BANK_00_START (ATBOY_ERAM_END + 1u)
#define ATBOY_WRAM_BANK_00_END 0xCFFFu

#define ATBOY_WRAM_BANK_NN_START (ATBOY_WRAM_BANK_00_END + 1u)
#define ATBOY_WRAM_BANK_NN_END 0xDFFFu

/* ==========================================
 * Echo RAM
 * ========================================== */

#define ATBOY_ECHO_RAM_START (ATBOY_WRAM_BANK_NN_END + 1u)
#define ATBOY_ECHO_RAM_END 0xFDFFu

/* ==========================================
 * Object Attribute Memory
 * ========================================== */

#define ATBOY_OAM_START (ATBOY_ECHO_RAM_END + 1u)
#define ATBOY_OAM_END 0xFE9Fu

/* ==========================================
 * Prohibited Memory
 * ========================================== */

#define ATBOY_PROHIBITED_START (ATBOY_OAM_END + 1u)
#define ATBOY_PROHIBITED_END 0xFEFFu

/* ==========================================
 * I/O Registers
 * ========================================== */

#define ATBOY_IO_START (ATBOY_PROHIBITED_END + 1u)
#define ATBOY_IO_END 0xFF7Fu

/* ==========================================
 * High RAM
 * ========================================== */

#define ATBOY_HRAM_START (ATBOY_IO_END + 1u)
#define ATBOY_HRAM_END 0xFFFEu

/* ==========================================
 * Interrupt Enable Register
 * ========================================== */

#define ATBOY_IE_START (ATBOY_HRAM_END + 1u)
#define ATBOY_IE_END 0xFFFFu

struct bus {
    /* Bus lines A0-A15 */
    uint16_t A;

    /* Bus lines D0-D7 */
    uint8_t D;

    struct cart *cart;
    mem_bank8k vram;
    mem_bank8k wram;
    union oam_sprite_attr_entry *oam;
    uint8_t hram[0xFFFF - 0xFF80];
    struct {
        uint8_t joypad_input;
        uint16_t serial;
        struct {
            uint8_t DIV;
            uint8_t TIMA;
            uint8_t TMA;
            uint8_t TAC;
        } timer;
        uint8_t interrupts;
        uint8_t audio[23];
        uint8_t wave_pattern[16];
        uint8_t lcd[0xc];
        uint8_t oam_dma_transfer;
        /* sys, spd, vram select unused */
        uint8_t boot_rom_mapping;
    } ioregs;
    uint8_t ie;
};

extern void atboy_read_u8(struct bus *);
extern void atboy_write_u8(struct bus *);

#endif
