#ifndef _CART_MBC_H
#define _CART_MBC_H

#include "cart.h"
#include "header.h"

extern struct cart *atboy_create_cart(struct cart *atboy,
                                      const struct image_header *);
extern uint8_t *atboy_cart_select_rom_bank(struct cart *, unsigned int bnk);
extern uint8_t *atboy_cart_select_ram_bank(struct cart *, unsigned int bnk);

#endif
