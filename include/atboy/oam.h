#ifndef _ATBOY_OAM_H
#define _ATBOY_OAM_H

#define ATBOY_OAM_ENTRY_FLAGS_MASK (0x000000FFUL)
#define ATBOY_OAM_ENTRY_FLAGS_PRIORITY (0x80UL)
#define ATBOY_OAM_ENTRY_FLAGS_YFLIP (0x40UL)
#define ATBOY_OAM_ENTRY_FLAGS_XFLIP (0x20UL)
#define ATBOY_OAM_ENTRY_FLAGS_DMGPAL (0x10UL)
#define ATBOY_OAM_ENTRY_FLAGS_BANK (0x08UL)
#define ATBOY_OAM_ENTRY_FLAGS_CGBPAL (0x07UL)

#include <stdint.h>
union oam_sprite_attr_entry {
    uint32_t word;
    struct {
        uint8_t y;
        uint8_t x;
        uint8_t tidx;
        uint8_t flags;
    };
};

#endif
