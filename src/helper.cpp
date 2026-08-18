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
    return gameboy->MMU.read(gameboy->reg.PC++);
}

// reads next two bytes of rom and returns them as uint16 encoded in little endian, then raises the PC by 2
uint16_t fetch_word(gameboy_t* gameboy)
{
    uint8_t low = fetch_byte(gameboy);
    uint8_t high = fetch_byte(gameboy);
    uint16_t return_value = (static_cast<uint16_t>(high) << 8) | low;
    return return_value;
}

// push two byte integer to the stack
void push_word(gameboy_t* gameboy, uint16_t value) {
    gameboy->reg.SP--;
    gameboy->MMU.write(gameboy->reg.SP, (value >> 8) & 0xFF); // MSB
    gameboy->reg.SP--;
    gameboy->MMU.write(gameboy->reg.SP, value & 0xFF);        // LSB
}

uint16_t fetch_word_debug(gameboy_t gameboy)
{
    uint8_t low = gameboy.MMU.read(gameboy.reg.PC++);
    uint8_t high = gameboy.MMU.read(gameboy.reg.PC++);
    return (static_cast<uint16_t>(high) << 8) | low;
}

uint16_t pop_word(gameboy_t* gameboy) {
    uint8_t low = gameboy->MMU.read(gameboy->reg.SP++);
    uint8_t high = gameboy->MMU.read(gameboy->reg.SP++);
    return (static_cast<uint16_t>(high) << 8) | low;
}