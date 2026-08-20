#include <gameboy.h>

uint8_t Joypad::read(MMU& mmu) 
{
    uint8_t joyp = mmu.read_raw_io(0xFF00); 
    uint8_t result = joyp | 0x0F;        // lower 4 bits to 1

    if (!(joyp & (1 << 4))) { 
        result &= direction_key; 
    }
    if (!(joyp & (1 << 5))) { 
        result &= action_key;
    }

    return result;
}   

void Joypad::handle_input(MMU& mmu, int key_bit, bool is_action, bool is_pressed) {
    uint8_t& matrix = is_action ? action_key : direction_key;
    bool was_pressed = !(matrix & (1 << key_bit));

    if (is_pressed) {
        matrix &= ~(1 << key_bit);
        
        if (!was_pressed) {
            uint8_t if_reg = mmu.read(0xFF0F);
            mmu.write(0xFF0F, if_reg | (1 << 4)); // Bit 4 = Joypad Interrupt
        }
    } else {
        matrix |= (1 << key_bit); // set Bit to 1, not pressed
    }
}