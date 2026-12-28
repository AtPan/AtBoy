#include "atboy/system.h"
#include "cart/cart.h"
#include "cart/header.h"
#include "cart/mbc.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static const uint8_t logo[] = {
    0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B, 0x03, 0x73, 0x00, 0x83,
    0x00, 0x0C, 0x00, 0x0D, 0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E,
    0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99, 0xBB, 0xBB, 0x67, 0x63,
    0x6E, 0x0E, 0xEC, 0xCC, 0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E,
};

struct atboy_system *atboy_init(struct atboy_system *restrict atboy,
                                const struct image_header *restrict head) {

    unsigned int i;
    uint8_t checksum = 0;
    struct cart *cart;

    if (!atboy || !head) {
        printf("atboy_init: Invalid pointers\n");
        return NULL;
    }

    for (i = 0;
         i < sizeof(logo) && i < sizeof(head->logo) && logo[i] == head->logo[i];
         i++)
        ;
    if (i != sizeof(logo)) {
        printf("Logo byte %d failed\n", i);
        return NULL;
    }

    uintptr_t start = (uintptr_t)&head->title;
    uintptr_t end = (uintptr_t)&head->header_checksum;

    for (uint8_t *b = (uint8_t *)start; (uintptr_t)b < end; b++) {

        checksum = (uint8_t)(checksum - *b - (uint8_t)1);
    }
    if (checksum != head->header_checksum) {
        printf("Checksum failed! Got %d, expected %d\n", checksum,
               head->header_checksum);
        return NULL;
    }

    cart = malloc(sizeof(*cart));
    if (cart == NULL)
        return NULL;

    atboy->bus.cart = cart;
    atboy_create_cart(cart, head);

    size_t offset = 0x0100UL;

    printf("GB ROM HEADER:\n");
    printf("\tEntry Point (0x%04lX - 0x%04lX): 0x%08X\n", offset,
           offset + (uint16_t)sizeof(head->ep), head->ep);
    offset += sizeof(head->ep);
    printf("\tNintendo Logo (0x%04lX - 0x%04lX): OK\n", offset,
           offset + sizeof(head->logo));
    offset += sizeof(head->logo);

    printf("\tTitle (0x%04lX - 0x%04lX): ", offset,
           offset + sizeof(head->title));
    for (unsigned int k = 0; k < sizeof(head->title); k++) {
        printf("%c", head->title[k]);
    }
    printf("\n");
    offset += sizeof(head->title);

    printf("\tCGB (0x%04lX - 0x%04lX): 0x%02X\n", offset,
           offset + sizeof(head->cgb), head->cgb);
    offset += sizeof(head->cgb);

    printf("\tNew Licensee Code (0x%04lX - 0x%04lX): 0x%04X\n", offset,
           offset + sizeof(head->new_licensee), head->new_licensee);
    offset += sizeof(head->new_licensee);

    printf("\tSGB (0x%04lX - 0x%04lX): 0x%02X\n", offset,
           offset + sizeof(head->sgb), head->sgb);
    offset += sizeof(head->sgb);

    printf("\tCart Type (0x%04lX - 0x%04lX): 0x%02X\n", offset,
           offset + sizeof(head->cart), head->cart);
    offset += sizeof(head->cart);

    printf("\tROM Size (0x%04lX - 0x%04lX): 0x%02X\n", offset,
           offset + sizeof(head->rom_size), head->rom_size);
    offset += sizeof(head->rom_size);

    printf("\tRAM Size (0x%04lX - 0x%04lX): 0x%02X\n", offset,
           offset + sizeof(head->ram_size), head->ram_size);
    offset += sizeof(head->ram_size);

    printf("\tDestination (0x%04lX - 0x%04lX): 0x%02X\n", offset,
           offset + sizeof(head->destination_code), head->destination_code);
    offset += sizeof(head->destination_code);

    printf("\tOld Licensee Code (0x%04lX - 0x%04lX): 0x%02X\n", offset,
           offset + sizeof(head->old_licensee), head->old_licensee);
    offset += sizeof(head->old_licensee);

    printf("\tROM Version (0x%04lX - 0x%04lX): 0x%02X\n", offset,
           offset + sizeof(head->rom_version), head->rom_version);
    offset += sizeof(head->rom_version);

    printf("\tHeader Checksum (0x%04lX - 0x%04lX): 0x%02X\n", offset,
           offset + sizeof(head->header_checksum), head->header_checksum);
    offset += sizeof(head->header_checksum);

    printf("\tGlobal Checksum (0x%04lX - 0x%04lX): 0x%04X\n", offset,
           offset + sizeof(head->global_checksum), head->global_checksum);
    offset += sizeof(head->global_checksum);

    return atboy;
}

void atboy_destroy(struct atboy_system *atboy) {
    if (!atboy || !atboy->bus.cart)
        return;

    if (atboy->bus.cart->ram)
        free(atboy->bus.cart->ram);
    free(atboy->bus.cart->rom);
}
