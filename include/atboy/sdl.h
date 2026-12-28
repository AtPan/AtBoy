#ifndef ATBOY_SDL_H
#define ATBOY_SDL_H

#include "atboy/system.h"
#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdint.h>

#define ATBOY_SCREEN_WIDTH 160
#define ATBOY_SCREEN_HEIGHT 144
#define ATBOY_SCREEN_SCALE 4

struct atboy_sdl {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;

    bool running;
};

extern bool atboy_sdl_init(struct atboy_sdl *);
extern bool atboy_sdl_poll(struct atboy_sdl *);
extern bool atboy_sdl_present(struct atboy_sdl *, const uint8_t *);
extern void atboy_sdl_destroy(struct atboy_sdl *);
extern void atboy_sdl_render(struct atboy_sdl *restrict sdl,
                             struct atboy_system *restrict atboy);

#endif
