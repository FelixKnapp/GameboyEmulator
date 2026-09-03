/// \author Felix Knapp
/// \brief  Gameboy Emulator in c/cpp runs with T cycles(4 T cycles = 1 Mcycle)
/// \todo   implement savestates

#include <iostream>
#include <vector>
#include <memory>
#include <fstream>
#include <filesystem>
#include <string>

#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>
#include <roms.h>
#include <gameboy.h>

// action keys
#define KEY_A       SDLK_O
#define KEY_B       SDLK_P
#define KEY_START   SDLK_TAB
#define KEY_SELECT  SDLK_RETURN

// direction keys
#define KEY_UP      SDLK_W
#define KEY_DOWN    SDLK_S
#define KEY_LEFT    SDLK_A
#define KEY_RIGHT   SDLK_D

#ifndef DEBUG
    #define DEBUG
#endif

const double TARGET_FRAME_MS = 1000.0 / 59.73;

typedef class {
    public:
        SDL_Window*         window;
        SDL_Renderer*       renderer;
        SDL_Texture*        texture;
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

void get_user_args(config_t* config) 
{
    printf("Please enter the scale factor: (original resolution: 160*144): ");
    scanf( "%hhd", &config->scale_factor);
    printf("\n");
    return;
}


void set_configs(config_t* config)
{
    *config = (config_t) 
    {
        .window_width = 160,
        .window_height = 144,
        .scale_factor = config->scale_factor,
        .fg_colour = 0xFFFFFFFF,     // white but doesnt really matter cause of PPU handling the colour
        .bg_colour = 0x000000FF,     // black
        .pixel_outlines = false,     // not yet implemented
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

    sdl->texture = SDL_CreateTexture(
        sdl->renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        160, 
        144
    );

    if(!sdl->texture) {
        SDL_Log("<ERROR> SDL Texture could not be initialized: %s\n", SDL_GetError());
        return false;
    }

    SDL_SetTextureScaleMode(sdl->texture, SDL_SCALEMODE_NEAREST);

    return true;
}

// clear screen and set it to bg colour
void clear_screen(const sdl_t sdl) {
    #if defined(GREEN)
        SDL_SetRenderDrawColor(sdl.renderer, 0x25, 0x25, 0x25, 0xFF);
        #elif defined(YELLOW)
        SDL_SetRenderDrawColor(sdl.renderer, 0x4E, 0x26, 0x00, 0xFF);
        #elif defined(BLUE)
        SDL_SetRenderDrawColor(sdl.renderer, 0x00, 0x22, 0x3A, 0xFF);
        #elif defined(RED)
        SDL_SetRenderDrawColor(sdl.renderer, 0x31, 0x00, 0x00, 0xFF);
        #else 
        SDL_SetRenderDrawColor(sdl.renderer, 0x4E, 0x3F, 0x2A, 0xFF);
    #endif
    SDL_RenderClear(sdl.renderer);
    SDL_RenderPresent(sdl.renderer);
}

size_t get_ram_size(uint8_t ram_type) {
    switch (ram_type) {
        case 0x02: return 0x2000;  // 8 KB (1 Bank)
        case 0x03: return 0x8000;  // 32 KB (4 Banks)
        case 0x04: return 0x20000; // 128 KB
        case 0x05: return 0x10000; // 64 KB
        default: return 0;         // 0 KB (No Ram)
    }
}

std::unique_ptr<Cartridge> create_cartridge(std::vector<uint8_t> rom)
{
    uint8_t mbc_type = rom[0x0147];
    uint8_t ram_type = rom[0x0149];
    size_t ram_size = get_ram_size(ram_type);

    switch (mbc_type)
    {
        case 0x00: // ROM Only
            SDL_Log("Type: 0x%02X. ROM only\n", mbc_type);
            return std::make_unique<ROMOnly>(std::move(rom));

        case 0x01: // MBC1
        case 0x02: // MBC1 + RAM
        case 0x03: // MBC1 + RAM + BATTERY
            SDL_Log("Type: 0x%02X. MBC1\n", mbc_type);
            return std::make_unique<MBC1>(std::move(rom), ram_size); // 32 KB RAM

        case 0x13:
            SDL_Log("MBC3 not yet implemented, used for Pokemon games\nShutting down Emulator\n");
            return nullptr;

        default:
            SDL_Log("Unsupported MBC type 0x%02X, falling back to ROMOnly\n", mbc_type);
            return std::make_unique<ROMOnly>(std::move(rom));
    }
}

std::string get_save_filename(const std::string& rom_path) {
    std::filesystem::path p(rom_path);

    std::filesystem::path save_path = std::filesystem::path("saves") / p.stem();
    save_path.replace_extension(".sav");

    return save_path.string();
}

bool init_gameboy(char* rom_current_name, gameboy_t* gameboy)
{
    const uint32_t entry_point = 0x0100;
    FILE* rom_current = fopen(rom_current_name, "rb");
    if(rom_current == NULL)
    {
        SDL_Log("Could not open rom file\n");
        return false;
    }

    fseek(rom_current, 0 , SEEK_END);
    const size_t rom_size = ftell(rom_current);
    rewind(rom_current);

    if (rom_size < 0x0150)
    {
        SDL_Log("ROM file is too small or invalid\n");
        fclose(rom_current);
        return false;
    }

    std::vector<uint8_t> rom_buffer(rom_size);

    size_t read_bytes = fread(rom_buffer.data(), 1, rom_size, rom_current);
    fclose(rom_current);

    if(read_bytes < rom_size)
    {
        SDL_Log("Error while reading ROM\n");
        return false;
    }

    auto cartridge = create_cartridge(std::move(rom_buffer));

    if(!cartridge)
    {

        SDL_Log("Could not create Cartridge\n");
        return false;
    }

    gameboy->MMU.load_cartridge(std::move(cartridge));

    gameboy->reg.PC = entry_point;
    gameboy->rom_name = rom_current_name;
    gameboy->save_file_path = get_save_filename(gameboy->rom_name);
    SDL_Log("Save file name: %s", gameboy->save_file_path.c_str());

    // load save game
    if(!gameboy->MMU.load_cartridge_ram(gameboy->save_file_path)) {
        SDL_Log("Could not create save file\n");
    }
    

    return true;
}

void init_post_boot_state(gameboy_t* gameboy) {
    gameboy->reg.IME = false;
    gameboy->interrupt_pending = false;

    // CPU-Register
    gameboy->reg.AF = 0x01B0;
    gameboy->reg.BC = 0x0013;
    gameboy->reg.DE = 0x00D8;
    gameboy->reg.HL = 0x014D;
    gameboy->reg.SP = 0xFFFE;
    gameboy->reg.PC = 0x0100;

    // Timers
    gameboy->MMU.write(0xFF04, 0x00); // DIV
    gameboy->MMU.write(0xFF05, 0x00); // TIMA
    gameboy->MMU.write(0xFF06, 0x00); // TMA
    gameboy->MMU.write(0xFF07, 0x00); // TAC

    // Sound
    gameboy->MMU.write(0xFF10, 0x80); // NR10
    gameboy->MMU.write(0xFF11, 0xBF); // NR11
    gameboy->MMU.write(0xFF12, 0xF3); // NR12
    gameboy->MMU.write(0xFF14, 0xBF); // NR14
    gameboy->MMU.write(0xFF16, 0x3F); // NR21
    gameboy->MMU.write(0xFF17, 0x00); // NR22
    gameboy->MMU.write(0xFF19, 0xBF); // NR24
    gameboy->MMU.write(0xFF1A, 0x7F); // NR30
    gameboy->MMU.write(0xFF1B, 0xFF); // NR31
    gameboy->MMU.write(0xFF1C, 0x9F); // NR32
    gameboy->MMU.write(0xFF1E, 0xBF); // NR33
    gameboy->MMU.write(0xFF20, 0xFF); // NR41
    gameboy->MMU.write(0xFF21, 0x00); // NR42
    gameboy->MMU.write(0xFF22, 0x00); // NR43
    gameboy->MMU.write(0xFF23, 0xBF); // NR30
    gameboy->MMU.write(0xFF24, 0x77); // NR50
    gameboy->MMU.write(0xFF25, 0xF3); // NR51
    gameboy->MMU.write(0xFF26, 0xF1); // NR52 (Sound on)

    // LCD Controller & Display
    gameboy->MMU.write(0xFF40, 0x91); // LCDC (LCD & Background activated)
    gameboy->MMU.write(0xFF42, 0x00); // SCY
    gameboy->MMU.write(0xFF43, 0x00); // SCX
    gameboy->MMU.write(0xFF45, 0x00); // LYC
    gameboy->MMU.write(0xFF47, 0xFC); // BGP (Background Palette)
    gameboy->MMU.write(0xFF48, 0xFF); // OBP0
    gameboy->MMU.write(0xFF49, 0xFF); // OBP1
    gameboy->MMU.write(0xFF4A, 0x00); // WY
    gameboy->MMU.write(0xFF4B, 0x00); // WX

    // Interrupts
    gameboy->MMU.write(0xFFFF, 0x00); // IE (Interrupt Enable Register)

    // disable Boot ROM
    gameboy->MMU.write(0xFF50, 0x01);
}


// TODO: safestates
/*void save_safestate(gameboy_t* gameboy) 
{
    
}

void load_safestate(gameboy_t* gameboy) 
{

}*/

void handle_input(state_t* state, gameboy_t* gameboy) 
{
    SDL_Event event;

    while(SDL_PollEvent(&event)) 
    {
        switch (event.type)            
        {
            case SDL_EVENT_QUIT:
                *state = STOPPED;
                break;

            case SDL_EVENT_KEY_DOWN: {
                bool is_pressed = true;
                switch (event.key.key) 
                {
                    case SDLK_SPACE:
                        if(*state == RUNNING) {
                            *state = PAUSED;
                            SDL_Log("==========PAUSED==========");
                        }
                        else {
                            *state = RUNNING;
                            SDL_Log("=========UNPAUSED=========");
                        }
                        break;

                    case SDLK_ESCAPE:
                        *state = STOPPED;
                        break;

                    case KEY_A:         gameboy->joypad.handle_input(gameboy->MMU, 0, true, is_pressed); break;
                    case KEY_B:         gameboy->joypad.handle_input(gameboy->MMU, 1, true, is_pressed); break;
                    case KEY_SELECT:     gameboy->joypad.handle_input(gameboy->MMU, 2, true, is_pressed); break;
                    case KEY_START:    gameboy->joypad.handle_input(gameboy->MMU, 3, true, is_pressed); break;

                    case KEY_LEFT:      gameboy->joypad.handle_input(gameboy->MMU, 0, false, is_pressed); break;
                    case KEY_RIGHT:     gameboy->joypad.handle_input(gameboy->MMU, 1, false, is_pressed); break;
                    case KEY_UP:        gameboy->joypad.handle_input(gameboy->MMU, 2, false, is_pressed); break;
                    case KEY_DOWN:      gameboy->joypad.handle_input(gameboy->MMU, 3, false, is_pressed); break;
                }
                break;
            }

            case SDL_EVENT_KEY_UP: {
                bool is_pressed = false;
                switch (event.key.key) 
                {
                    case KEY_A:         gameboy->joypad.handle_input(gameboy->MMU, 0, true, is_pressed); break;
                    case KEY_B:         gameboy->joypad.handle_input(gameboy->MMU, 1, true, is_pressed); break;
                    case KEY_SELECT:     gameboy->joypad.handle_input(gameboy->MMU, 2, true, is_pressed); break;
                    case KEY_START:    gameboy->joypad.handle_input(gameboy->MMU, 3, true, is_pressed); break;

                    case KEY_LEFT:      gameboy->joypad.handle_input(gameboy->MMU, 0, false, is_pressed); break;
                    case KEY_RIGHT:     gameboy->joypad.handle_input(gameboy->MMU, 1, false, is_pressed); break;
                    case KEY_UP:        gameboy->joypad.handle_input(gameboy->MMU, 2, false, is_pressed); break;
                    case KEY_DOWN:      gameboy->joypad.handle_input(gameboy->MMU, 3, false, is_pressed); break;

                    default: break;
                }
                break;
            }
        }
    }
}

void cleanup(const sdl_t sdl, gameboy_t* gameboy)
{
    clear_screen(sdl);
    // save game
    if(!gameboy->MMU.save_cartridge_ram(gameboy->save_file_path)) {
        SDL_Log("Error while saving game\n");

    }
    SDL_Log("Saving to file: %s\n", gameboy->save_file_path.c_str());
    SDL_Delay(400);

    SDL_DestroyRenderer(sdl.renderer);
    SDL_DestroyWindow(sdl.window);
    SDL_Quit();
}

int main(int argc, char** argv)
{
    sdl_t sdl;
    config_t config;
    gameboy_t gameboy;
    gameboy.MMU.set_joypad(&gameboy.joypad);
    state_t state = RUNNING;
    class Interrupt Interrupt;
    gameboy.opcode_prefix = false;

    if(argc  <= 1)
    {
        std::cout << "There is no ROM file." << std::endl;
        exit(EXIT_FAILURE);
    }
    if(argc > 2)
    {
        SDL_Log("Too many roms\n");
    }

    get_user_args(&config);

    set_configs(&config);

    if(!init_sdl(&sdl, config)) {
        exit(EXIT_FAILURE);
    }

    if(!init_gameboy(argv[1], &gameboy)) {
        exit(EXIT_FAILURE);
    }

    init_post_boot_state(&gameboy);

    // initial screen clearand set it to black of chosen color scheme
    clear_screen(sdl);


    #ifdef DEBUG
    const char* debug_file_name = "debug/debug_output.txt";
    gameboy.debug_lines = 0;
    // clear debug file initially
    FILE* debug_output_file = fopen(debug_file_name, "wb");
    fclose(debug_output_file);
    // then set to append
    debug_output_file = fopen(debug_file_name, "ab");
    #endif

   // int cycles = 0;

    // main emulator loop
    while(state != STOPPED)
    {
        handle_input(&state, &gameboy);

        if (state == PAUSED) continue;

        uint64_t start_frame_time = SDL_GetPerformanceCounter();

        /*
        for (size_t total_cycles = 0; total_cycles < 70224; total_cycles += cycles) {
            if (Interrupt.halted) {
                cycles = 4;
            } else {
                cycles = emulate_instructions(&gameboy, &Interrupt);

                #ifdef DEBUG
                if(!emulate_instructions_debug_output(gameboy, debug_output_file)) {
                    goto end_cleanup;
                }
                #endif
            }

            gameboy.Timer.update(cycles, gameboy.MMU);
            gameboy.PPU.update(cycles, gameboy.MMU);

            if(gameboy.interrupt_pending){
                gameboy.interrupt_pending = false;
                gameboy.reg.IME = true;
            }
            else {
                cycles += Interrupt.handle(&gameboy);
            }
        }*/
        size_t total_cycles = 0;
        while (total_cycles < 70224) {
            int step_cycles = 0;

            if (Interrupt.halted) {
                step_cycles = 4;
            } else {
                // Einmalige Instruktionsausführung!
                step_cycles = emulate_instructions(&gameboy, &Interrupt);
            }

            // Interrupts verarbeiten und Zyklen aufaddieren
            if (gameboy.interrupt_pending) {
                gameboy.interrupt_pending = false;
                gameboy.reg.IME = true;
            } else {
                step_cycles += Interrupt.handle(&gameboy);
            }

            // PPU und Timer mit den EXAKTEN Zyklen dieses Schritts füttern
            gameboy.Timer.update(step_cycles, gameboy.MMU);
            gameboy.PPU.update(step_cycles, gameboy.MMU);

            total_cycles += step_cycles;

            #ifdef DEBUG
            // Debug-Log nur lesen, NICHT neu ausführen!
            emulate_instructions_debug_output(gameboy, debug_output_file);
            #endif
        }

        // Render Screenin SDL3
        SDL_UpdateTexture(sdl.texture, NULL, gameboy.PPU.framebuffer, 160 * sizeof(uint32_t));
        SDL_RenderClear(sdl.renderer);
        SDL_RenderTexture(sdl.renderer, sdl.texture, NULL, NULL);
        SDL_RenderPresent(sdl.renderer);
        
        uint64_t end_frame_time = SDL_GetPerformanceCounter();

        double elapsed_time = (double)((end_frame_time - start_frame_time) * 1000) / SDL_GetPerformanceFrequency();
        double waited_time = TARGET_FRAME_MS - elapsed_time;

        if (elapsed_time < TARGET_FRAME_MS) {
            SDL_Delay((uint32_t)(waited_time));
        }
        #ifdef DEBUG
        std::cout << "Time for frame: " << elapsed_time << " ms" << std::endl;
        #endif
    }

    goto end_cleanup;

    end_cleanup:
    cleanup(sdl, &gameboy);
    exit(EXIT_SUCCESS);
}