#include "atboy/sdl.h"
#include "atboy/system.h"

#include <string.h>

bool atboy_sdl_init(struct atboy_sdl *sdl) {
    if (!sdl)
        return false;

    *sdl = (struct atboy_sdl){0};

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        return false;
    }

    if (!SDL_CreateWindowAndRenderer(
            "ATBOY", ATBOY_SCREEN_WIDTH * ATBOY_SCREEN_SCALE,
            ATBOY_SCREEN_HEIGHT * ATBOY_SCREEN_SCALE, SDL_WINDOW_RESIZABLE,
            &sdl->window, &sdl->renderer)) {

        SDL_Log("Window creation failed: %s", SDL_GetError());
        atboy_sdl_destroy(sdl);
        return false;
    }

    /* Preserve the Game Boy's aspect ratio. */
    if (!SDL_SetRenderLogicalPresentation(sdl->renderer, ATBOY_SCREEN_WIDTH,
                                          ATBOY_SCREEN_HEIGHT,
                                          SDL_LOGICAL_PRESENTATION_LETTERBOX)) {

        SDL_Log("Logical presentation failed: %s", SDL_GetError());
        atboy_sdl_destroy(sdl);
        return false;
    }

    /* Create framebuffer texture. */
    sdl->texture = SDL_CreateTexture(sdl->renderer, SDL_PIXELFORMAT_RGBA32,
                                     SDL_TEXTUREACCESS_STREAMING,
                                     ATBOY_SCREEN_WIDTH, ATBOY_SCREEN_HEIGHT);

    if (!sdl->texture) {
        SDL_Log("Texture creation failed: %s", SDL_GetError());
        atboy_sdl_destroy(sdl);
        return false;
    }

    /* Keep individual Game Boy pixels sharp. */
    if (!SDL_SetTextureScaleMode(sdl->texture, SDL_SCALEMODE_NEAREST)) {

        SDL_Log("Texture scaling setup failed: %s", SDL_GetError());
        atboy_sdl_destroy(sdl);
        return false;
    }

    sdl->running = true;

    return true;
}

bool atboy_sdl_poll(struct atboy_sdl *sdl) {
    SDL_Event event;

    if (!sdl)
        return false;

    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
            sdl->running = false;
            break;

        case SDL_EVENT_KEY_DOWN:
            if (event.key.key == SDLK_ESCAPE)
                sdl->running = false;
            break;

        default:
            break;
        }
    }

    return sdl->running;
}

bool atboy_sdl_present(struct atboy_sdl *sdl, const uint8_t *pixels) {
    void *texture_pixels;
    int pitch;

    if (!sdl || !pixels || !sdl->texture)
        return false;

    if (!SDL_LockTexture(sdl->texture, NULL, &texture_pixels, &pitch)) {

        SDL_Log("Texture lock failed: %s", SDL_GetError());
        return false;
    }

    /* Copy framebuffer into the SDL texture. */
    for (int y = 0; y < ATBOY_SCREEN_HEIGHT; ++y) {
        memcpy((uint8_t *)texture_pixels + y * pitch,
               pixels + y * ATBOY_SCREEN_WIDTH * 4, ATBOY_SCREEN_WIDTH * 4);
    }

    SDL_UnlockTexture(sdl->texture);

    SDL_SetRenderDrawColor(sdl->renderer, 0, 0, 0, 255);
    SDL_RenderClear(sdl->renderer);

    SDL_RenderTexture(sdl->renderer, sdl->texture, NULL, NULL);

    SDL_RenderPresent(sdl->renderer);

    return true;
}

void atboy_sdl_destroy(struct atboy_sdl *sdl) {
    if (!sdl)
        return;

    if (sdl->texture)
        SDL_DestroyTexture(sdl->texture);

    if (sdl->renderer)
        SDL_DestroyRenderer(sdl->renderer);

    if (sdl->window)
        SDL_DestroyWindow(sdl->window);

    SDL_Quit();

    *sdl = (struct atboy_sdl){0};
}

void atboy_sdl_render(struct atboy_sdl *restrict sdl,
                      struct atboy_system *restrict atboy) {
    (void)sdl;
    (void)atboy;

    static uint8_t framebuffer[ATBOY_SCREEN_HEIGHT][ATBOY_SCREEN_WIDTH][4] = {
        0};

    for (int y = 0; y < ATBOY_SCREEN_HEIGHT; ++y) {
        for (int x = 0; x < ATBOY_SCREEN_WIDTH; ++x) {

            uint8_t shade = (uint8_t)((x + y) % 256);

            framebuffer[y][x][0] = shade;
            framebuffer[y][x][1] = shade;
            framebuffer[y][x][2] = shade;
            framebuffer[y][x][3] = 255;
        }
    }

    atboy_sdl_present(sdl, (uint8_t *)framebuffer);
}
