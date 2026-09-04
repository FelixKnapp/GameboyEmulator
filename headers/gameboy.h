#pragma once

#include <iostream>
#include <vector>
#include <memory>
#include <fstream>
#include <filesystem>
#include <string>
#include <cstdint>

#include <SDL3/SDL.h>

class MMU;
class Joypad;

const uint16_t hram_offset = 0xFF00;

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
    bool IME;
} registers_t;

class Cartridge {
public:
    virtual ~Cartridge() = default;
    virtual uint8_t read(uint16_t addr) = 0;
    virtual void write(uint16_t addr, uint8_t value) = 0;

    virtual bool save_ram(const std::string&) { return false; }
    virtual bool load_ram(const std::string&) { return false; }
};

class Joypad {
public:
    uint8_t action_key = 0xFF;              // start, select, a, b
    uint8_t direction_key = 0xFF;           // up, down, left, right

    uint8_t read(MMU& mmu);
    void handle_input(MMU& mmu, int key_bit, bool is_action, bool is_pressed);
};


class MMU {
private:
    uint8_t vram[0x2000]{};   // 8 KB Video RAM
    uint8_t wram[0x2000]{};   // 8 KB Work RAM
    uint8_t oam[0xA0]{};      // 160 Bytes Sprite-Attribute
    uint8_t io[0x80]{};       // I/O-Register
    uint8_t hram[0x7F]{};     // High RAM
    uint8_t ie_register{0};

    std::unique_ptr<Cartridge> cartridge;

    Joypad* joypad = nullptr;

public:
    MMU() {
        io[0x05] = 0x00; // TIMA
        io[0x06] = 0x00; // TMA
        io[0x07] = 0x00; // TAC
        io[0x10] = 0x80; // NR10
        io[0x11] = 0xBF; // NR11
        io[0x12] = 0xF3; // NR12
        io[0x14] = 0xBF; // NR14
        io[0x40] = 0x91; // LCDC
        io[0x41] = 0x85; // STAT 
        io[0x47] = 0xFC; // BGP 
        io[0x48] = 0xFF; // OBP0
        io[0x49] = 0xFF; // OBP1
    }
    void set_joypad(Joypad* j) { joypad = j; }

    void load_cartridge(std::unique_ptr<Cartridge> cart) {
        cartridge = std::move(cart);
    }

    Cartridge* get_cartridge() const {
        return cartridge.get();
    }

    bool save_cartridge_ram(const std::string& filename) {
        if (cartridge) return cartridge->save_ram(filename);
        return false;
    }

    bool load_cartridge_ram(const std::string& filename) {

        if (cartridge) return cartridge->load_ram(filename);
        return false;
    }

    // only for io register do not use 
    uint8_t read_raw_io(uint16_t address) {
        if (address < 0xFF00 || address > 0xFF80) return 0xFF;
        return io[address - 0xFF00];
    }

    void write_raw_io(uint16_t address, uint8_t value) {
    if (address >= 0xFF00 && address < 0xFF80) {
        io[address - 0xFF00] = value;
    }
    }

    uint8_t read(uint16_t address) {
    if (address < 0x8000 || (address >= 0xA000 && address < 0xC000)) {
        if (cartridge) return cartridge->read(address);
        return 0xFF;
    } 
    else if (address < 0xA000) {
        return vram[address & 0x1FFF];
    } 
    else if (address < 0xE000) {
        return wram[address - 0xC000];
    } 
    else if (address < 0xFE00) {
        return wram[address - 0xE000]; 
    } 
    else if (address < 0xFEA0) {
        return oam[address - 0xFE00];
    } 
    else if (address < 0xFF00) {
        return 0xFF; // Unusable
    } 
    else if (address == 0xFF00) {
        return joypad->read(*this); // input reading
    }
    else if (address == 0xFF0F) {
        return io[0x0F] | 0xE0; // IME (interrupt flag)
    }
    else if (address == 0xFF41) {
        return io[0x41] | 0x80; // Bit 7 ist immer 1 auf DMGs
    }
    else if (address < 0xFF80) {
        return io[address - 0xFF00];
    } 
    else if (address < 0xFFFF) {
        return hram[address - 0xFF80];
    } 
    else { // 0xFFFF
        return ie_register;
    }
}

    void write(uint16_t address, uint8_t value) {
        if (address < 0x8000 || (address >= 0xA000 && address < 0xC000)) {
            if (cartridge) cartridge->write(address, value);
        } 
        else if (address < 0xA000) {
            vram[address - 0x8000] = value;
        } 
        else if (address < 0xE000) {
            wram[address - 0xC000] = value;
        } 
        else if (address < 0xFE00) {
            wram[address - 0xE000] = value; // Echo RAM
        } 
        else if (address < 0xFEA0) {
            oam[address - 0xFE00] = value;
        } 
        else if (address < 0xFF00) {
            // Unusable
        } 
        else if (address < 0xFF80) {
            // DMA Transfer
            if (address == 0xFF46) {
                uint16_t src = static_cast<uint16_t>(value) << 8;
                for (uint16_t i = 0; i < 0xA0; ++i) {
                    oam[i] = read(src + i);
                }
            }
            else if (address == 0xFF41) { 
                uint8_t current = io[0x41];
                io[0x41] = (value & 0xF8) | (current & 0x07);
            } 
            else if (address == 0xFF44) { 
                io[0x44] = 0;
            } 
            else if (address == 0xFF45) {
                io[0x45] = value;
            }
            else {
                io[address - 0xFF00] = value;
            }
        } 
        else if (address == 0xFF0F) {
            io[0x0F] = value; // EMI flag register
        }
        else if (address < 0xFFFF) {
            hram[address - 0xFF80] = value;
        } 
        else { // 0xFFFF
            ie_register = value;
        }
    }
};

class Timer {
private:
    uint16_t internal_counter{0};
    uint32_t tima_counter{0};     

    uint8_t div{0};   // 0xFF04
    uint8_t tima{0};  // 0xFF05
    uint8_t tma{0};   // 0xFF06
    uint8_t tac{0};   // 0xFF07

public:
    void update(int cycles, MMU& mmu) {
        internal_counter += cycles;
        div = (internal_counter >> 8) & 0xFF;

        if ((tac & 0x04) == 0) {
            return;
        }

        uint32_t threshold = get_clock_threshold();
        tima_counter += cycles;

        while (tima_counter >= threshold) {
            tima_counter -= threshold;

            if (tima == 0xFF) {
                tima = tma;
                
                uint8_t interrupt_flags = mmu.read(0xFF0F);
                mmu.write(0xFF0F, interrupt_flags | (1 << 2));
            } else {
                tima++;
            }
        }
    }

    int get_clock_threshold() const {
        switch (tac & 0x03) {
            case 0: return 1024; // 4096 Hz
            case 1: return 16;   // 262144 Hz
            case 2: return 64;   // 65536 Hz
            case 3: return 256;  // 16384 Hz
            default: return 1024;
        }
    }

    void write(uint16_t addr, uint8_t value) {
        switch (addr) {
            case 0xFF04: 
                internal_counter = 0;
                div = 0;
                break;
            case 0xFF05: tima = value; break;
            case 0xFF06: tma = value; break;
            case 0xFF07: tac = value; break;
        }
    }

    uint8_t read(uint16_t addr) const {
        switch (addr) {
            case 0xFF04: return div;
            case 0xFF05: return tima;
            case 0xFF06: return tma;
            case 0xFF07: return tac;
            default: return 0xFF;
        }
    }
};

class ROMOnly : public Cartridge {
private:
    std::vector<uint8_t> rom;
public:
    explicit ROMOnly(std::vector<uint8_t> rom_data) : rom(std::move(rom_data)) {}

    uint8_t read(uint16_t addr) override {
        if (addr < 0x8000 && addr < rom.size()) {
            return rom[addr];
        }
        return 0xFF;
    }

    void write(uint16_t, uint8_t) override {
    }
};

class MBC1 : public Cartridge {
private:
    std::vector<uint8_t> rom;
    std::vector<uint8_t> ram;

    bool ram_enabled{false};
    uint8_t rom_bank{1};     
    uint8_t ram_bank{0};
    uint8_t banking_mode{0}; 

public:
    MBC1(std::vector<uint8_t> rom_data, size_t ram_size) 
        : rom(std::move(rom_data)) {
        ram.resize(ram_size, 0);
    }

    uint8_t read(uint16_t addr) override {
        // --- ROM AREA ---
        if (addr < 0x4000) {
            return rom[addr];
        } 
        else if (addr < 0x8000) {
            uint32_t bank = rom_bank;
            uint32_t final_addr = (bank * 0x4000) + (addr - 0x4000);
            return rom[final_addr % rom.size()];
        }
        // --- EXTERNAL RAM AREA ---
        else if (addr >= 0xA000 && addr < 0xC000) {
            if (!ram_enabled || ram.empty()) return 0xFF;

            uint32_t bank = (banking_mode == 1) ? ram_bank : 0;
            uint32_t final_addr = (bank * 0x2000) + (addr - 0xA000);
            return ram[final_addr % ram.size()];
        }
        return 0xFF;
    }

    void write(uint16_t addr, uint8_t value) override {
        if (addr < 0x2000) {
            ram_enabled = ((value & 0x0F) == 0x0A);
        }
        else if (addr < 0x4000) {
            uint8_t bank = value & 0x1F;
            if (bank == 0) bank = 1;
            rom_bank = (rom_bank & 0x60) | bank;
        }
        else if (addr < 0x6000) {
            if (banking_mode == 0) {
                rom_bank = (rom_bank & 0x1F) | ((value & 0x03) << 5);
            } else {
                ram_bank = value & 0x03;
            }
        }
        else if (addr < 0x8000) {
            banking_mode = value & 0x01;
        }
        else if (addr >= 0xA000 && addr < 0xC000) {
            if (ram_enabled && !ram.empty()) {
                uint32_t bank = (banking_mode == 1) ? ram_bank : 0;
                uint32_t final_addr = (bank * 0x2000) + (addr - 0xA000);
                ram[final_addr % ram.size()] = value;
            }
        }
    }

    bool save_ram(const std::string& filename) override 
    {
    if (ram.empty()) return false;

    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) return false;

    file.write(reinterpret_cast<const char*>(ram.data()), ram.size());
    return file.good();
    }

    bool load_ram(const std::string& filename) override 
    {
    if (ram.empty()) return false;

    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::fill(ram.begin(), ram.end(), 0x00);
        return false;
    }

    file.read(reinterpret_cast<char*>(ram.data()), ram.size());
    return file.good();
    }
};

class PPU {
    bool stat_line_high{false};
public:
    uint32_t framebuffer[144][160]{}; // RGB-Pixels
    int ppu_cycles = 0;
    uint8_t mode = 2;
    uint8_t window_line_counter = 0;

    enum MODE {
        HBLANK = 0,
        VBLANK = 1,
        OAM_SEARCH = 2, 
        TRANSFER = 3
    };

    void request_stat_interrupt(MMU& mmu);
    void check_stat_interrupt(MMU& mmu, uint8_t current_mode);
    void change_mode(uint8_t new_mode, MMU& mmu);
    void update(int cycles, MMU& mmu);
    void render_scanline(MMU& mmu);
    void render_background(MMU& mmu, uint8_t ly);
    void render_sprites(MMU& mmu, uint8_t ly);
    void render_window(MMU& mmu, uint8_t ly);
    uint32_t get_color(uint8_t color_id, uint8_t palette_reg);
};

namespace Flag {
    constexpr uint8_t Z = 1 << 7; // Bit 7: Zero
    constexpr uint8_t N = 1 << 6; // Bit 6: Subtract
    constexpr uint8_t H = 1 << 5; // Bit 5: Half Carry
    constexpr uint8_t C = 1 << 4; // Bit 4: Carry
}

typedef struct {
    std::string rom_name;
    std::string save_file_path;
    std::string save_state_path;
    registers_t reg;
    bool interrupt_pending;
    bool opcode_prefix;
    long long unsigned debug_lines;
    class MMU MMU;
    class Timer Timer;
    class PPU PPU;
    class Joypad joypad;
} gameboy_t;

const uint8_t opcode_cycles[256] = {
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

const std::vector<uint8_t> opcode_lengths = {
    // 0x0X
    1, 3, 1, 1, 1, 1, 2, 1, 3, 1, 1, 1, 1, 1, 2, 1,
    // 0x1X
    2, 3, 1, 1, 1, 1, 2, 1, 2, 1, 1, 1, 1, 1, 2, 1,
    // 0x2X
    2, 3, 1, 1, 1, 1, 2, 1, 2, 1, 1, 1, 1, 1, 2, 1,
    // 0x3X
    2, 3, 1, 1, 1, 1, 2, 1, 2, 1, 1, 1, 1, 1, 2, 1,
    // 0x4X
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    // 0x5X
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    // 0x6X
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    // 0x7X
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    // 0x8X
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    // 0x9X
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    // 0xAX
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    // 0xBX
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    // 0xCX
    1, 1, 3, 3, 3, 1, 2, 1, 1, 1, 3, 1, 3, 3, 2, 1,
    // 0xDX
    1, 1, 3, 1, 3, 1, 2, 1, 1, 1, 3, 1, 3, 1, 2, 1,
    // 0xEX
    2, 1, 1, 1, 1, 1, 2, 1, 2, 1, 3, 1, 1, 1, 2, 1,
    // 0xFF
    2, 1, 1, 1, 1, 1, 2, 1, 2, 1, 3, 1, 1, 1, 2, 1
};


// helper functions
// sets flag
void set_flag(uint8_t flag, bool condition, uint8_t& F);

bool get_flag(uint8_t flag, uint8_t F);

// reads byte at PC and increments PC after
uint8_t fetch_byte(gameboy_t* gameboy);

// reads 2byte integer in little endian
uint16_t fetch_word(gameboy_t* gameboy);
// same as fetch word but doesnt influence anything
uint16_t fetch_word_debug(gameboy_t gameboy);

// pop 2 byte integer
uint16_t pop_word(gameboy_t* gameboy);
// push 2 byte int to stack
void push_word(gameboy_t* gameboy, uint16_t value);


// main functions

bool emulate_instructions_debug_output(gameboy_t& gameboy, FILE* debug_output_file);
int emulate_instructions(gameboy_t* gameboy, class Interrupt* Interrupt);

class Interrupt {
private:
    uint8_t ie;
    uint8_t if_reg;
    uint8_t pending;

public:
    bool halted{false};
    int handle(gameboy_t* gameboy) 
    {
        ie = gameboy->MMU.read(0xFFFF); // Interrupt Enable Register
        if_reg = gameboy->MMU.read(0xFF0F); // Interrupt Flag Register
        pending = ie & if_reg & 0x1F; // only lowest five bits

        if (pending == 0) return 0;

        if (halted) {
            halted = false;
        }

        // handle interrupts if IME
        if (gameboy->reg.IME) {
            gameboy->reg.IME = false;

            // find interrupt with highest Priority (Bit 0 to 4)
            for (int i = 0; i < 5; ++i) {
                if (pending & (1 << i)) {
                    // Clear Interrupt Flag Bit
                    gameboy->MMU.write(0xFF0F, if_reg & ~(1 << i));
                    // Push PC to Stack
                    push_word(gameboy, gameboy->reg.PC);
                    // Jump to Vector Table (0x0040 + i * 0x08)
                    gameboy->reg.PC = 0x0040 + (i * 0x08);
                    break;
                }
            }
            return 20;
        }
        return 0;
    }
};