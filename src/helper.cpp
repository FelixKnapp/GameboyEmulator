#include <gameboy.h>

// helper functions for opcodes
// sets flag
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

// reads byte at PC and increments PC after
uint8_t fetch_byte(gameboy_t* gameboy)
{
    return gameboy->MMU.read(gameboy->registers.PC++);
}

// reads 2byte integer in little endian
uint16_t fetch_word(gameboy_t* gameboy)
{
    uint8_t low = fetch_byte(gameboy);
    uint8_t high = fetch_byte(gameboy);
    return (static_cast<uint16_t>(high) << 8) | low;
}

uint16_t fetch_word_debug(gameboy_t gameboy)
{
    uint8_t low = gameboy.MMU.read(gameboy.registers.PC++);
    uint8_t high = gameboy.MMU.read(gameboy.registers.PC++);
    return (static_cast<uint16_t>(high) << 8) | low;
}

uint16_t pop_word(gameboy_t* gameboy) {
    uint8_t low = gameboy->MMU.read(gameboy->registers.SP++);
    uint8_t high = gameboy->MMU.read(gameboy->registers.SP++);
    return (static_cast<uint16_t>(high) << 8) | low;
}