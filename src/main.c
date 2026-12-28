#include "atboy/opcode.h"
#include "atboy/sdl.h"
#include "atboy/system.h"
#include "cart/cart.h"
#include "cart/header.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

extern void atboy_test(struct atboy_system *atboy);

static struct atboy_system *load_rom(struct atboy_system *restrict atboy,
                                     const char *restrict rom) {
    if (!atboy || !rom)
        return NULL;

    FILE *fh = fopen(rom, "r");
    if (fh == NULL)
        return NULL;

    mem_bank16k head;
    if (fread(&head, 1, sizeof(mem_bank16k), fh) != sizeof(mem_bank16k)) {
        printf("Failed to read first block\n");
        return NULL;
    }
    struct image_header *ih = (struct image_header *)&head[0x0100];
    if (!atboy_init(atboy, ih)) {
        printf("Failed\n");
        return NULL;
    }

    fseek(fh, 0, SEEK_END);
    unsigned long romlen = (unsigned)ftell(fh);
    fseek(fh, 0, SEEK_SET);
    if (fread(atboy->bus.cart->rom, 1, romlen, fh) != romlen) {
        printf("Failed to read rom\n");
        return NULL;
    }

    fclose(fh);
    return atboy;
}

int main(int argc, const char *argv[]) {
    /* Load ROM */

    /* Initialize Systems */

    /* Execute Frames */
    /* Read Opcode */
    /* Execute Opcode */
    /* Update Global State */
    /* Draw Scanline */

    (void)argc;
    (void)argv;

    struct atboy_system atboy = {0};
    struct atboy_sdl sdl = {0};

    atboy_sdl_init(&sdl);
    load_rom(&atboy, "Extra Bases (USA).gb");

    atboy_test(&atboy);

    while (atboy_sdl_poll(&sdl)) {
        // Process GBoy Interrupts

        atboy_read_opcode(&atboy);
        atboy_execute_opcode(&atboy);

        // Update Screen
        atboy_sdl_render(&sdl, &atboy);
    }

    atboy_destroy(&atboy);

    return 0;
}
