#pragma once

#include <iostream>
#include <vector>
#include <memory>
#include <fstream>
#include <filesystem>
#include <string>


#include <SDL3/SDL.h>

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

class Cartridge {
public:
    virtual ~Cartridge() = default;
    virtual uint8_t read(uint16_t addr) = 0;
    virtual void write(uint16_t addr, uint8_t value) = 0;

    virtual bool save_ram(const std::string&) { return false; }
    virtual bool load_ram(const std::string&) { return false; }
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

public:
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

    uint8_t read(uint16_t address) {
        if (address < 0x8000 || (address >= 0xA000 && address < 0xC000)) {
            if (cartridge) return cartridge->read(address);
            return 0xFF;
        } 
        else if (address < 0xA000) {
            return vram[address - 0x8000];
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
            io[address - 0xFF00] = value;
        } 
        else if (address < 0xFFFF) {
            hram[address - 0xFF80] = value;
        } 
        else { // 0xFFFF
            ie_register = value;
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
            // Bank 0 ist immer fest im Bereich 0x0000 - 0x3FFF
            return rom[addr];
        } 
        else if (addr < 0x8000) {
            // Umschaltbare ROM-Bank (0x4000 - 0x7FFF)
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
    registers_t registers;
    class MMU MMU;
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


// helper functions
// sets flag
void set_flag(uint8_t flag, bool condition, uint8_t& F);

// reads byte at PC and increments PC after
uint8_t fetch_byte(gameboy_t* gameboy);

// reads 2byte integer in little endian
uint16_t fetch_word(gameboy_t* gameboy);
// same as fetch word but doesnt influence anything
uint16_t fetch_word_debug(gameboy_t gameboy);

// pop 2 byte integer
uint16_t pop_word(gameboy_t* gameboy);


// main functions

bool emulate_instructions_debug_output(gameboy_t& gameboy, const char* debug_file_name);
int emulate_instructions(gameboy_t* gameboy);