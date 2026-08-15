#include <iostream>
#include <roms.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>

typedef class {
    public:
        SDL_Window*         window;
        SDL_Renderer*       renderer;
        SDL_AudioSpec       want, have;
        SDL_AudioDeviceID   dev;
} sdl_t;

typedef class {
    public:
        uint32_t window_width;
        uint32_t window_height;
        uint8_t scale_factor;
        uint32_t fg_colour;
        uint32_t bg_colour;
        bool pixel_outlines;
} config_t;

typedef enum {
    RUNNING,
    PAUSED,
    STOPPED
} state_t;

void set_configs(config_t* config)
{
    *config = (config_t) 
    {
        .window_width = 160,
        .window_height = 144,
        .scale_factor = 8,
        .fg_colour = 0xFFFFFFFF,     // white
        .bg_colour = 0x000000FF,     // black
        .pixel_outlines = false,
    };
}

bool init_sdl(sdl_t* sdl, config_t config)
{
    
    sdl->window = SDL_CreateWindow("GameBoy Emulator", config.window_width * config.scale_factor, config.window_height * config.scale_factor, 0);

    if(!sdl->window) {
        SDL_Log("<ERROR> SDL Window could not be initialized: %s\n", SDL_GetError());
        return false;
    }

    sdl->renderer = SDL_CreateRenderer(sdl->window, NULL);

    if(!sdl->renderer) {
        SDL_Log("<ERROR> SDL Renderer could not be initialized: %s\n", SDL_GetError());
        return false;
    }

    return true;
}

// clear screen and set it to bg colour
void clear_screen(const sdl_t sdl, const config_t config) {
    const uint8_t r = (config.bg_colour >> 24) & 0xFF;
    const uint8_t g = (config.bg_colour >> 16) & 0xFF;
    const uint8_t b = (config.bg_colour >>  8) & 0xFF;
    const uint8_t a = (config.bg_colour >>  0) & 0xFF;

    SDL_SetRenderDrawColor(sdl.renderer, r, g, b, a);
    SDL_RenderClear(sdl.renderer);
}

void cleanup(const sdl_t sdl)
{
    SDL_DestroyRenderer(sdl.renderer);
    SDL_DestroyWindow(sdl.window);
    SDL_Quit();
}

int main()
{

    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "x11");
    sdl_t sdl;
    config_t config;
    state_t state = RUNNING;

    set_configs(&config);

    if(!init_sdl(&sdl, config)) {
        exit(EXIT_FAILURE);
    }

    // initial screen clear
    clear_screen(sdl, config);

    while(state != STOPPED)
    {
        // linux window closing
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            switch (event.type)
            {
                case SDL_EVENT_QUIT:
                    state = STOPPED;
                    break;
            }
        }


        SDL_RenderPresent(sdl.renderer);
        SDL_Delay(16);
    }

    cleanup(sdl);
    exit(EXIT_SUCCESS);
}