/// \author Felix Knapp
/// \brief  Gameboy Emulator in c/cpp runs with T cycles

#include <iostream>
#include <roms.h>
#include <vector>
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

// registers 
typedef struct {
	struct {
		union {
			struct {
				unsigned char F;
				unsigned char A;
			};
			unsigned short AF;
		};
	};
	
	struct {
		union {
			struct {
				unsigned char C;
				unsigned char B;
			};
			unsigned short BC;
		};
	};
	
	struct {
		union {
			struct {
				unsigned char E;
				unsigned char D;
			};
			unsigned short DE;
		};
	};
	
	struct {
		union {
			struct {
				unsigned char L;
				unsigned char H;
			};
			unsigned short HL;
		};
	};
	
	unsigned short SP;
	unsigned short PC;
} registers_t;


class MMU {
private:
    uint8_t vram[0x2000];   // 8 KB Video RAM
    uint8_t wram[0x2000];   // 8 KB Work RAM
    uint8_t oam[0xA0];      // 160 Bytes Sprite-Attributes
    uint8_t io[0x80];       // I/O-Register
    uint8_t hram[0x7F];     // High RAM



public:
    // placeholder for ROM
    uint8_t ie_register;
    std::vector<uint8_t> rom;

    uint8_t read(uint16_t address) {
        if (address < 0x8000) {
            return rom[address]; // ROM-Zugriff
        } else if (address < 0xA000) {
            return vram[address - 0x8000];
        } else if (address < 0xC000) {
            // External RAM (Cartridge)
            return 0xFF; 
        } else if (address < 0xE000) {
            return wram[address - 0xC000];
        } else if (address < 0xFE00) {
            return wram[address - 0xE000];
        } else if (address < 0xFEA0) {
            return oam[address - 0xFE00];
        } else if (address < 0xFF00) {
            return 0xFF; // Unusable Area
        } else if (address < 0xFF80) {
            return io[address - 0xFF00];
        } else if (address < 0xFFFF) {
            return hram[address - 0xFF80];
        } else if (address == 0xFFFF) {
            return ie_register;
        }
        return 0xFF;
    }

    void write(uint16_t address, uint8_t value) {
        if (address < 0x8000) {
        } else if (address < 0xA000) {
            vram[address - 0x8000] = value;
        } else if (address < 0xC000) {
            // External RAM write
        } else if (address < 0xE000) {
            wram[address - 0xC000] = value;
        } else if (address < 0xFE00) {
            wram[address - 0xE000] = value;
        } else if (address < 0xFEA0) {
            oam[address - 0xFE00] = value;
        } else if (address < 0xFF00) {
            // Unusable
        } else if (address < 0xFF80) {
            // Some adresses have special logic
            io[address - 0xFF00] = value;
        } else if (address < 0xFFFF) {
            hram[address - 0xFF80] = value;
        } else if (address == 0xFFFF) {
            ie_register = value;
        }
    }
};

namespace Flag {
    constexpr uint8_t Z = 1 << 7; // Bit 7: Zero
    constexpr uint8_t N = 1 << 6; // Bit 6: Subtract
    constexpr uint8_t H = 1 << 5; // Bit 5: Half Carry
    constexpr uint8_t C = 1 << 4; // Bit 4: Carry
}

typedef struct {
    std::string rom_name;
    registers_t registers;
    class MMU MMU;

    bool display[160][144];
} gameboy_t;

const uint8_t opcode_cycles[256] {
    // 0x0x
    4, 12,  8,  8,  4,  4,  8,  4, 20,  8,  8,  8,  4,  4,  8,  4,
    // 0x1x
    4, 12,  8,  8,  4,  4,  8,  4, 12,  8,  8,  8,  4,  4,  8,  4,
    // 0x2x
    12, 12,  8,  8,  4,  4,  8,  4, 12,  8,  8,  8,  4,  4,  8,  4,
    // 0x3x
    12, 12,  8,  8, 12, 12, 12,  4, 12,  8,  8,  8,  4,  4,  8,  4, 
    // 0x4x
    4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
    // 0x5x
    4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
    // 0x6x
    4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
    // 0x7x
    8,  8,  8,  8,  8,  8,  4,  8,  4,  4,  4,  4,  4,  4,  8,  4,
    // 0x8x
    4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
    // 0x9x
    4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
    // 0xAx
    4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
    // 0xBx
    4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
    // 0xCx
    20, 12, 16, 16, 24, 16,  8, 16, 20, 16, 16,  4, 24, 24,  8, 16, 
    // 0xDx
    20, 12, 16,  0, 24, 16,  8, 16, 20, 16, 16,  0, 24,  0,  8, 16,
    // 0xEx
    12, 12,  8,  0,  0, 16,  8, 16, 16,  4, 16,  0,  0,  0,  8, 16,
    // 0xFx
    12, 12,  8,  4,  0, 16,  8, 16, 12,  8, 16,  4,  0,  0,  8, 16
};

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
    SDL_RenderPresent(sdl.renderer);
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

    if (gameboy->MMU.rom.size() < rom_size) {
        gameboy->MMU.rom.resize(rom_size); 
    }

    size_t read_bytes = fread(gameboy->MMU.rom.data(), 1, rom_size, rom_current);
    fclose(rom_current);

    if(read_bytes < rom_size)
    {
        SDL_Log("Error while reading ROM\n");
        return false;
    }

    gameboy->registers.PC = entry_point;
    gameboy->rom_name = rom_current_name;
    // initially disable all interupts
    gameboy->MMU.ie_register = 0;

    return true;
}

void init_post_boot_state(gameboy_t* gameboy) {
    // CPU-Register
    gameboy->registers.AF = 0x01B0;
    gameboy->registers.BC = 0x0013;
    gameboy->registers.DE = 0x00D8;
    gameboy->registers.HL = 0x014D;
    gameboy->registers.SP = 0xFFFE;
    gameboy->registers.PC = 0x0100;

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
    gameboy->MMU.write(0xFF26, 0xF1); // NR52 (Sound EIN)

    // LCD Controller & Display
    gameboy->MMU.write(0xFF40, 0x91); // LCDC (LCD & Background aktiviert)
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
}


// helper functions for opcodes
void set_flag(uint8_t flag, bool condition, uint8_t& F)
{
    if (condition) {
        F |= flag;             // set flag
    }
    else {
        F &= flag;             // unset flag
    }

    F &= 0xF0;                 // set lowest 4 bits to 0
}

// helper for fetch word
uint8_t fetch_byte(gameboy_t* gameboy)
{
    return gameboy->MMU.rom[gameboy->registers.PC++];
}

// reads byte in little endian
uint16_t fetch_word(gameboy_t* gameboy)
{
    uint8_t low = fetch_byte(gameboy);
    uint8_t high = fetch_byte(gameboy);
    return (static_cast<uint16_t>(high) << 8) | low;
}

uint16_t fetch_word_debug(gameboy_t gameboy)
{
    uint8_t low = gameboy.MMU.rom[gameboy.registers.PC++];
    uint8_t high = gameboy.MMU.rom[gameboy.registers.PC++];
    return (static_cast<uint16_t>(high) << 8) | low;
}

#ifdef DEBUG
void emulate_instructions_debug_output(gameboy_t gameboy, const char* debug_file_name) 
{

    uint8_t opcode = gameboy.MMU.rom[gameboy.registers.PC];
    FILE* debug_output_file = fopen(debug_file_name, "a");
    
    fprintf(debug_output_file, "Opcode: 0x%02X, Adress: 0x%04X, Length: ", opcode, gameboy.registers.PC);

    switch(opcode) 
    {
        // miscellaneous
        case 0x00:
            fprintf(debug_output_file, "%d Byte, Desc: NOP\n", 1);
            break;
        case 0x2F:
            fprintf(debug_output_file, "%d Byte, Desc: CPL\n", 1);
            break;

        // INC
        case 0x04:
            fprintf(debug_output_file, "%d Byte, Desc: INC B\n", 1);
            break;

        case 0x3C:
            fprintf(debug_output_file, "%d Byte, Desc: INC A\n", 1);
            break;

        // LD
        case 0x60:
            fprintf(debug_output_file, "%d Byte, Desc: LD H, B\n", 1);
            break;
        case 0x73:
            fprintf(debug_output_file, "%d Byte, Desc: LD [HL], E\n", 1);
            break;

        // JP
        case 0xC3:
            fprintf(debug_output_file, "%d Bytes, Desc: JP n16\n", 3);
            break;
        
        default:
            fprintf(debug_output_file, "unknown, Desc: unknwon or unimplemented opcode\n");
            break;
    }

    fclose(debug_output_file);
}
#endif

int emulate_instructions(gameboy_t* gameboy) 
{
    uint8_t opcode = gameboy->MMU.rom[gameboy->registers.PC];
    uint8_t cycles = opcode_cycles[opcode];

    switch(opcode) 
    {
        // miscellaneous
        case 0x00:
            // NOP          LENGTH: 1               CYCLES: 4                DESC: Does nothing
            gameboy->registers.PC += 1;
            return cycles;

        case 0x2F:
            // CPL          LENGTH: 1               CYCLES: 4                DESC: inverts register A (bitwisse not)  
            gameboy->registers.A = ~gameboy->registers.A;
            gameboy->registers.PC += 1;
            return cycles;


        // INC
        case 0x03:
            // INC BC       LENGTH: 1                CYCLES: 4               DESC: increments register BC
            gameboy->registers.BC++;
            gameboy->registers.PC += 1;
            return cycles;

        case 0x04: {
            // INC B        LENGTH: 1                CYCLES: 4               DESC: increments register B
            bool half_carry = ((gameboy->registers.B & 0x0F) == 0x0F);

            gameboy->registers.B++;

            set_flag(Flag::Z, gameboy->registers.B == 0, gameboy->registers.F);
            set_flag(Flag::N, false, gameboy->registers.F);
            set_flag(Flag::H, half_carry, gameboy->registers.F);

            gameboy->registers.PC += 1;
            return cycles;
        }

        case 0x3C: {
            // INC A        LENGTH: 1                CYCLES: 4               DESC: increments register A
            bool half_carry = ((gameboy->registers.A & 0x0F) == 0x0F);

            gameboy->registers.A++;

            set_flag(Flag::Z, gameboy->registers.A == 0, gameboy->registers.F);
            set_flag(Flag::N, false, gameboy->registers.F);
            set_flag(Flag::H, half_carry, gameboy->registers.F);

            gameboy->registers.PC += 1;
            return cycles;
        }


        // LD
        case 0x60:
            // LD H, B      LENGTH: 1                CYCLES: 4              DESC: load value in B into register H
            gameboy->registers.H =  gameboy->registers.B;
            gameboy->registers.PC += 1;
            return cycles;

        case 0x73:
            // LD [HL], E   LENGTH: 1                CYCLES: 8              DESC: load value in E into byte pointed to in [HL]
            gameboy->MMU.write(gameboy->registers.HL, gameboy->registers.E);
            gameboy->registers.PC += 1;
            return cycles;

        // JP
        case 0xC3:
            // JP a16       LENGTH: 3                CYCLES: 16              DESC: jump to adress n16
            gameboy->registers.PC = fetch_word(gameboy);
            return cycles;

        default:
            #ifndef DEBUG
            SDL_Log("<ERROR> Invalid or unimplemented opcode: 0x%X\n", opcode);
            #endif
            return cycles;
    }
}





void cleanup(const sdl_t sdl)
{
    SDL_DestroyRenderer(sdl.renderer);
    SDL_DestroyWindow(sdl.window);
    SDL_Quit();
}

int main(int argc, char** argv)
{
    sdl_t sdl;
    config_t config;
    gameboy_t gameboy;
    state_t state = RUNNING;

    const char* debug_file_name = "debug/debug_output.txt";
    

    if(argc  <= 1)
    {
        std::cout << "There is no ROM file." << std::endl;
        exit(EXIT_FAILURE);
    }
    if(argc > 2)
    {
        SDL_Log("Too many roms\n");
    }

    set_configs(&config);

    if(!init_sdl(&sdl, config)) {
        exit(EXIT_FAILURE);
    }

    if(!init_gameboy(argv[1], &gameboy)) {
        exit(EXIT_FAILURE);
    }

    // initial screen clear
    clear_screen(sdl, config);

    #ifdef DEBUG
    // clear debug file initially
    FILE* debug_output_file = fopen(debug_file_name, "w");
    fclose(debug_output_file);
    #endif

    // main emulator loop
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


        
        // inst handling
        #ifdef DEBUG
        emulate_instructions_debug_output(gameboy, debug_file_name);
        #endif
        int cycles = emulate_instructions(&gameboy);
        SDL_Log("Cycles: %d\n", cycles);

        SDL_RenderPresent(sdl.renderer);
        SDL_Delay(16);
    }

    cleanup(sdl);
    exit(EXIT_SUCCESS);
}