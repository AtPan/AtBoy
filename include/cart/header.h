#ifndef _CART_HEADER_H
#define _CART_HEADER_H

#include <stdint.h>

struct image_header {
    uint32_t ep;
    uint8_t logo[48];
    uint8_t title[15];
    uint8_t cgb;
    uint16_t new_licensee;
    uint8_t sgb;
    uint8_t cart;
    uint8_t rom_size;
    uint8_t ram_size;
    uint8_t destination_code;
    uint8_t old_licensee;
    uint8_t rom_version;
    uint8_t header_checksum;
    uint16_t global_checksum;
} __attribute__((packed));

#define CART_MBC0 ((uint8_t)0x00)
#define CART_MBC1 ((uint8_t)0x01)
#define CART_MBC1_RAM ((uint8_t)0x02)
#define CART_MBC1_RAM_BAT ((uint8_t)0x03)
#define CART_MBC2 ((uint8_t)0x05)
#define IH sizeof(struct image_header)

#endif
