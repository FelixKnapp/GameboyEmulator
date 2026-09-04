#include <gameboy.h>

// TODO: implement all opcodes

// emulate gameboy opcodes and return T-cycles
int emulate_instructions(gameboy_t* gameboy, class Interrupt* Interrupt) 
{
    const static uint8_t cycles_prefixed = 1;
    uint8_t opcode = gameboy->MMU.read(gameboy->reg.PC);
    uint8_t cycles = opcode_cycles[opcode];

    gameboy->reg.PC++;
    


    // all prefixed opcodes have length 1
    if(gameboy->opcode_prefix) 
    {
        gameboy->opcode_prefix = false;

        switch (opcode)
        {
            //* ---------------------------------------------RL---------------------------------------------
            case 0x12: {
                // RL D                     DESC: rotate all bits of D left by one, through the carry flag
                bool carry_flag_old = get_flag(Flag::C, gameboy->reg.F);
                bool carry_flag_new = (gameboy->reg.D & 0x80) != 0;
                gameboy->reg.D <<= 1;

                if (carry_flag_old) {
                    gameboy->reg.D |= 1;
                }

                set_flag(Flag::Z, gameboy->reg.D == 0, gameboy->reg.F);
                set_flag(Flag::N, false, gameboy->reg.F);
                set_flag(Flag::H, false, gameboy->reg.F);
                set_flag(Flag::C, carry_flag_new, gameboy->reg.F);
                break;
            }
            //* ---------------------------------------------SLA---------------------------------------------
            case 0x23: {
                // SLA E                    DESC: shift all bits of E left by one, most significant bit gets masked off into flag C
                bool carry_flag = (gameboy->reg.E & 0x80) >> 7;
                gameboy->reg.E = (gameboy->reg.E << 1) & 0xFF;

                set_flag(Flag::C, carry_flag, gameboy->reg.F);
                set_flag(Flag::Z, gameboy->reg.E == 0, gameboy->reg.F);
                set_flag(Flag::H, false, gameboy->reg.F);
                set_flag(Flag::N, false, gameboy->reg.F);
                break;
            }case 0x27: {
                // SLA A                    DESC: shift all bits of A left by one, most significant bit gets masked off into flag C
                bool carry_flag = (gameboy->reg.A & 0x80) >> 7;
                gameboy->reg.A = (gameboy->reg.A << 1) & 0xFF;

                set_flag(Flag::C, carry_flag, gameboy->reg.F);
                set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
                set_flag(Flag::H, false, gameboy->reg.F);
                set_flag(Flag::N, false, gameboy->reg.F);
                break;
            }
            //* ---------------------------------------------SRL---------------------------------------------
            case 0x3F: {
                // SRL A                    DESC: Shift A to right one bit
                bool carry = (gameboy->reg.A & 0x01) != 0;
                gameboy->reg.A >>= 1;

                set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
                set_flag(Flag::N, false, gameboy->reg.F);
                set_flag(Flag::H, false, gameboy->reg.F);
                set_flag(Flag::C, carry, gameboy->reg.F);
                break;
            }
            //* ---------------------------------------------SWAP---------------------------------------------
            case 0x37: {
                // SWAP A                   DESC: Swap upper and lower 4 Bits of r8
                gameboy->reg.A = (gameboy->reg.A << 4) | (gameboy->reg.A >> 4);
                break;
            }
            //* ---------------------------------------------BIT---------------------------------------------
            case 0x7E: {
                // BIT 7, [HL]              DESC: Test if bit 7 in [HL] is set
                uint8_t byte = gameboy->MMU.read(gameboy->reg.HL);
                bool bit_seven = (byte >> 7) & (0x01);
                set_flag(Flag::Z, !bit_seven, gameboy->reg.F);
                set_flag(Flag::N, false, gameboy->reg.F);
                set_flag(Flag::H, true, gameboy->reg.F);
                break;
            }
            case 0x7F: {
                // BIT 7, A                 DESC: Test if bit 7 in reg A is set
                bool bit_seven = (gameboy->reg.A >> 7) & (0x01);
                set_flag(Flag::Z, !bit_seven, gameboy->reg.F);
                set_flag(Flag::N, false, gameboy->reg.F);
                set_flag(Flag::H, true, gameboy->reg.F);
                break;
            }
            //* ---------------------------------------------RES---------------------------------------------
            case 0x87: 
                // RES 0, A                 DESC: set bit 0 of reg A to 0
                gameboy->reg.A &= ~(1 << 0);
                break;

            default: 
                #ifndef DEBUG
                    SDL_Log("Unimplemented prefixed opcode: 0x%02X\n", opcode);
                #endif
                return cycles_prefixed;
        }
        return cycles_prefixed;
    }




    switch(opcode) 
    {
        //* ---------------------------------------------miscellaneous---------------------------------------------
        case 0x00:
            // NOP          LENGTH: 1               CYCLES: 4                DESC: Does nothing
            return cycles;
        case 0x37:
            // SCF          LENGTH: 1               CYCLES: 4                DESC: Set carry Flag
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, true, gameboy->reg.F);
            return cycles;
        case 0x2F:
            // CPL          LENGTH: 1               CYCLES: 4                DESC: inverts register A (bitwisse not)  
            gameboy->reg.A = ~gameboy->reg.A;
            return cycles;
        case 0x76:
            // HALT         LENGTH: 1               CYCLES: -                DESC: set cpu to low powermode
            Interrupt->halted = true;
            return 0;
        
        case 0xF3:
            // DI           LENGTH: 1               CYCLES: 4                DESC: disable interrupts (unset IME)
            gameboy->reg.IME = false;
            return cycles;
        case 0xFB: 
            // EI           LENGTH: 1               CYCLES: 4                DESC: enable interrupts after next inst (set IME)
            gameboy->interrupt_pending = true;
            return cycles;

        case 0x27: {
            // DAA          LENGTH: 1               CYCLES: 4                DESC: Decimal Adjust Accumulator
            uint8_t a = gameboy->reg.A;
            bool n = get_flag(Flag::N, gameboy->reg.F);
            bool h = get_flag(Flag::H, gameboy->reg.F);
            bool c = get_flag(Flag::C, gameboy->reg.F);

            if (!n) {
                if (c || a > 0x99) { a += 0x60; set_flag(Flag::C, true, gameboy->reg.F); }
                if (h || (a & 0x0F) > 0x09) { a += 0x06; }
            } else {
                if (c) { a -= 0x60; }
                if (h) { a -= 0x06; }
            }
        
            gameboy->reg.A = a;
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            return cycles;
        }

        case 0x07: {
            // RLA          LENGTH: 1               CYCLES: 4               DESC: Rotate A left through carry flag
            bool carry_flag = (gameboy->reg.A & 0x80) != 0;
            uint8_t old_carry = get_flag(Flag::C, gameboy->reg.F) ? 1 : 0;
            gameboy->reg.A = (gameboy->reg.A << 1) | old_carry;

            set_flag(Flag::Z, false, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, carry_flag, gameboy->reg.F);
            return cycles;
    }
    

        // PREFIX
        case 0xCB:
            gameboy->opcode_prefix = true;
            return cycles;


        //* ---------------------------------------------SBC---------------------------------------------
        case 0xDE: {
            // SBC A, n8    LENGTH: 2               CYCLES: 8               DESC: Subtract the value n8 and the carry flag from A
            uint8_t n8 = fetch_byte(gameboy);
            uint8_t c = get_flag(Flag::C, gameboy->reg.F) ? 1 : 0;

            int result = gameboy->reg.A - n8 - c;

            bool half_carry = ((gameboy->reg.A & 0x0F) - (n8 & 0x0F) - c) < 0;
            bool carry = result < 0;

            gameboy->reg.A = static_cast<uint8_t>(result);

            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            set_flag(Flag::C, carry, gameboy->reg.F);
            return cycles;
            return cycles;
        }


        //* ---------------------------------------------INC---------------------------------------------
        case 0x03:
            // INC BC       LENGTH: 1                CYCLES: 8               DESC: increments BC
            gameboy->reg.BC++;
            return cycles;
        case 0x04: {
            // INC B        LENGTH: 1                CYCLES: 4               DESC: increments B
            bool half_carry = ((gameboy->reg.B & 0x0F) == 0x0F);

            gameboy->reg.B++;

            set_flag(Flag::Z, gameboy->reg.B == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            return cycles;
        }
        case 0x13:
            // INC BC       LENGTH: 1                CYCLES: 8               DESC: increments BC
            gameboy->reg.DE++;
            return cycles;
        case 0x23:
            // INC HL       LENGTH: 1                CYCLES: 8               DESC: increments HL
            gameboy->reg.HL++;
            return cycles;
        case 0x2C: {
            // INC L        LENGTH: 1                CYCLES: 4               DESC: increments L
            bool half_carry = ((gameboy->reg.L & 0x0F) == 0x0F);

            gameboy->reg.L++;

            set_flag(Flag::Z, gameboy->reg.L == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            return cycles;
        }
        case 0x34: {
            // INC [HL]     LENGTH: 1                CYCLES: 12              DESC: increments [HL]
            uint8_t HL_byte = gameboy->MMU.read(gameboy->reg.HL);
            bool half_carry = ((HL_byte & 0x0F) == 0x0F);

            HL_byte++;

            set_flag(Flag::Z, HL_byte == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);

            gameboy->MMU.write(gameboy->reg.HL, HL_byte);
            return cycles;
        }
        case 0x3C: {
            // INC A        LENGTH: 1                CYCLES: 4               DESC: increments A
            bool half_carry = ((gameboy->reg.A & 0x0F) == 0x0F);

            gameboy->reg.A++;

            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            return cycles;
        }
        case 0x0C: {
            // INC C        LENGTH: 1                CYCLES: 4               DESC: increments C
            bool half_carry = ((gameboy->reg.C & 0x0F) == 0x0F);

            gameboy->reg.C++;

            set_flag(Flag::Z, gameboy->reg.C == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            return cycles;
        }
        case 0x1C: {
            // INC E        LENGTH: 1                CYCLES: 4               DESC: increments E
            bool half_carry = ((gameboy->reg.E & 0x0F) == 0x0F);

            gameboy->reg.E++;

            set_flag(Flag::Z, gameboy->reg.E == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            return cycles;
        }


        //* ---------------------------------------------DEC---------------------------------------------
        case 0x1D: {
            // DEC E        LENGTH: 1                CYCLES: 4               DESC: decrements E
            bool half_carry = ((gameboy->reg.E & 0x0F) == 0);
            gameboy->reg.E--;

            set_flag(Flag::Z, gameboy->reg.E == 0, gameboy->reg.F);
            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            return cycles;
        }
        case 0x0D: {
            // DEC C        LENGTH: 1                CYCLES: 4               DESC: decrements C
            bool half_carry = ((gameboy->reg.C & 0x0F) == 0);
            gameboy->reg.C--;

            set_flag(Flag::Z, gameboy->reg.C == 0, gameboy->reg.F);
            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            return cycles;
        }
        case 0x05: {
            // DEC B        LENGTH: 1                CYCLES: 4               DESC: decrements B
            bool half_carry = ((gameboy->reg.B & 0x0F) == 0);
            gameboy->reg.B--;

            set_flag(Flag::Z, gameboy->reg.B == 0, gameboy->reg.F);
            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            return cycles;
        }
        case 0x2D: {
            // DEC L        LENGTH: 1                CYCLES: 4               DESC: decrements L
            bool half_carry = ((gameboy->reg.L & 0x0F) == 0);
            gameboy->reg.L--;

            set_flag(Flag::Z, gameboy->reg.L == 0, gameboy->reg.F);
            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            return cycles;
        }
        case 0x3D: {
            // DEC A        LENGTH: 1                CYCLES: 4               DESC: decrements A
            bool half_carry = ((gameboy->reg.A & 0x0F) == 0);
            gameboy->reg.A--;

            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            return cycles;
        }
        case 0x35: {
            // DEC [HL]     LENGTH: 1                CYCLES: 12               DESC: decrements [HL]
            uint8_t byte_value = gameboy->MMU.read(gameboy->reg.HL);
            bool half_carry = ((byte_value & 0x0F) == 0);
            byte_value--;

            set_flag(Flag::Z, byte_value == 0, gameboy->reg.F);
            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);

            gameboy->MMU.write(gameboy->reg.HL, byte_value);
            return cycles;
        }
        case 0x0B:
            // DEC BC       LENGTH: 1                CYCLES: 8               DESC: decrements BC
            gameboy->reg.BC--;
            return cycles;
        case 0x1B:
            // DEC DE       LENGTH: 1                CYCLES: 8               DESC: decrements DE
            gameboy->reg.DE--;
            return cycles;
        case 0x2B:
            // DEC HL       LENGTH: 1                CYCLES: 8               DESC: decrements HL
            gameboy->reg.HL--;
            return cycles;
        case 0x3B:
            // DEC SP       LENGTH: 1                CYCLES: 8               DESC: decrements SP
            gameboy->reg.SP--;
            return cycles;

        //* ---------------------------------------------ADD--------------------------------------------- 
        case 0x09: {
            // ADD HL, BC   LENGTH: 1                CYCLES: 8              DESC: add register BC to register HL
            uint32_t result = static_cast<uint32_t>(gameboy->reg.HL) + gameboy->reg.BC; 
            // overflow from 11th bit
            bool half_carry = ((gameboy->reg.HL & 0x0FFF) + (gameboy->reg.BC & 0x0FFF)) > 0x0FFF;
            // overflow from 15th bit
            bool carry = result > 0xFFFF;

            set_flag(Flag::C, carry, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            
            gameboy->reg.HL = static_cast<uint16_t>(result);
            return cycles;
        }
        case 0x19: {
            // ADD HL, DE   LENGTH: 1                CYCLES: 8              DESC: add register DE to register HL
            uint32_t result = static_cast<uint32_t>(gameboy->reg.HL) + gameboy->reg.DE; 
            // overflow from 11th bit
            bool half_carry = ((gameboy->reg.HL & 0x0FFF) + (gameboy->reg.DE & 0x0FFF)) > 0x0FFF;
            // overflow from 15th bit
            bool carry = result > 0xFFFF;

            set_flag(Flag::C, carry, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            
            gameboy->reg.HL = static_cast<uint16_t>(result);
            return cycles;
        }
        case 0x86: {
            // ADD A, [HL]  LENGTH: 1               CYCLES: 8               DESC: add [HL] to A
            uint8_t HL_byte = (gameboy->MMU.read(gameboy->reg.HL));
            uint16_t result = static_cast<uint16_t>(gameboy->reg.A) + HL_byte;
            bool half_carry = ((gameboy->reg.A & 0x0F) + (HL_byte & 0x0F)) > 0x0F;
            bool carry = result > 0xFF;

            gameboy->reg.A = static_cast<uint8_t>(result);

            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            set_flag(Flag::C, carry, gameboy->reg.F);

            return cycles;
        }
        case 0xC6: {
            // ADD A, n8    LENGTH: 2               CYCLES: 8               DESC: add n8 to A
            uint8_t n8 = fetch_byte(gameboy);
            uint16_t result = static_cast<uint16_t>(gameboy->reg.A) + n8;
            bool half_carry = ((gameboy->reg.A & 0x0F) + (n8 & 0x0F)) > 0x0F;
            bool carry = result > 0xFF;

            gameboy->reg.A = static_cast<uint8_t>(result);

            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            set_flag(Flag::C, carry, gameboy->reg.F);

            return cycles;
        }
        case 0x83: {
            // ADD A, E     LENGTH: 2               CYCLES: 8               DESC: add E to A
            uint16_t result = static_cast<uint16_t>(gameboy->reg.A) + gameboy->reg.E;
            bool half_carry = ((gameboy->reg.A & 0x0F) + (gameboy->reg.E & 0x0F)) > 0x0F;
            bool carry = result > 0xFF;

            gameboy->reg.A = static_cast<uint8_t>(result);

            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            set_flag(Flag::C, carry, gameboy->reg.F);

            return cycles;
        }
        case 0x85: {
            // ADD A, L     LENGTH: 2               CYCLES: 8               DESC: add L to A
            uint16_t result = static_cast<uint16_t>(gameboy->reg.A) + gameboy->reg.L;
            bool half_carry = ((gameboy->reg.A & 0x0F) + (gameboy->reg.L & 0x0F)) > 0x0F;
            bool carry = result > 0xFF;

            gameboy->reg.A = static_cast<uint8_t>(result);

            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            set_flag(Flag::C, carry, gameboy->reg.F);

            return cycles;
        }

        //* ---------------------------------------------SUB---------------------------------------------
        case 0x96: {
            // SUB A, [HL]  LENGTH: 2               CYCLES: 8               DESC: Subtract [HL] from A
            uint8_t byte = gameboy->MMU.read(gameboy->reg.HL);
            bool half_carry = (gameboy->reg.A & 0x0F) < (byte & 0x0F);
            bool carry = byte > gameboy->reg.A;

            gameboy->reg.A -= byte;
            
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            set_flag(Flag::C, carry, gameboy->reg.F);
            return cycles;
        }
        case 0xD6: {
            // SUB A, n8    LENGTH: 2               CYCLES: 8               DESC: Subtract n8 from A
            uint8_t n8 = fetch_byte(gameboy);
            bool half_carry = (gameboy->reg.A & 0x0F) < (n8 & 0x0F);
            bool carry = n8 > gameboy->reg.A;

            gameboy->reg.A -= n8;
            
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            set_flag(Flag::C, carry, gameboy->reg.F);
            return cycles;
        }

        //* ---------------------------------------------AND---------------------------------------------
        case 0xA1:
            // AND A, C     LENGTH: 2               CYCLES: 8               DESC: Set A to the bitwise AND between A and C
            gameboy->reg.A &= gameboy->reg.C;
            set_flag(Flag::C, false, gameboy->reg.F);
            set_flag(Flag::H, true, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            return cycles;
        case 0xA7:
            // AND A, A     LENGTH: 2               CYCLES: 8               DESC: Set A to the bitwise AND between A and A
            gameboy->reg.A &= gameboy->reg.A;
            set_flag(Flag::C, false, gameboy->reg.F);
            set_flag(Flag::H, true, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            return cycles;
        case 0xE6:
            // AND A, n8    LENGTH: 2               CYCLES: 8               DESC: Set A to the bitwise AND between the value n8 and A
            gameboy->reg.A &= fetch_byte(gameboy);
            set_flag(Flag::C, false, gameboy->reg.F);
            set_flag(Flag::H, true, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            return cycles;

        
        //* ---------------------------------------------OR---------------------------------------------
        case 0xB0:
            // OR A, B      LENGTH: 1               CYCLES: 4               DESC: Set A to the bitwise OR with B
            gameboy->reg.A |= gameboy->reg.B;
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, false, gameboy->reg.F);
            return cycles;
        case 0xB1:
            // OR A, C      LENGTH: 1               CYCLES: 4               DESC: Set A to the bitwise OR with C
            gameboy->reg.A |= gameboy->reg.C;
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, false, gameboy->reg.F);
            return cycles;
        case 0xB2:
            // OR A, D      LENGTH: 1               CYCLES: 4               DESC: Set A to the bitwise OR with D
            gameboy->reg.A |= gameboy->reg.D;
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, false, gameboy->reg.F);
            return cycles;
        case 0xB3:
            // OR A, E      LENGTH: 1               CYCLES: 4               DESC: Set A to the bitwise OR with E
            gameboy->reg.A |= gameboy->reg.E;
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, false, gameboy->reg.F);
            return cycles;
        case 0xB4:
            // OR A, H      LENGTH: 1               CYCLES: 4               DESC: Set A to the bitwise OR with H
            gameboy->reg.A |= gameboy->reg.H;
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, false, gameboy->reg.F);
            return cycles;
        case 0xB5:
            // OR A, L      LENGTH: 1               CYCLES: 4               DESC: Set A to the bitwise OR with L
            gameboy->reg.A |= gameboy->reg.L;
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, false, gameboy->reg.F);
            return cycles;
        case 0xB6:
            // OR A, [HL]   LENGTH: 1               CYCLES: 8               DESC: Set A to the bitwise OR with [HL]
            gameboy->reg.A |= gameboy->MMU.read(gameboy->reg.HL);
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, false, gameboy->reg.F);
            return cycles;
        case 0xF6: 
            // OR A, n8     LENGTH: 2               CYCLES: 8               DESC: Set A to the bitwise OR with n8
            gameboy->reg.A |= fetch_byte(gameboy);
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, false, gameboy->reg.F);
            return cycles;
            

        //* ---------------------------------------------XOR---------------------------------------------
        case 0xA9:
            // XOR A, C     LENGTH: 1               CYCLES: 4               DESC: Set A to the bitwise XOR with C
            gameboy->reg.A ^= gameboy->reg.C;
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, false, gameboy->reg.F);
            return cycles;
        case 0xAF:
            // XOR A, A     LENGTH: 1               CYCLES: 4               DESC: Set A to the bitwise XOR with itself
            gameboy->reg.A ^= gameboy->reg.A;
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, false, gameboy->reg.F);
            return cycles;


        //* ---------------------------------------------LD---------------------------------------------
        case 0x01:
            // LD BC, n16   LENGTH: 3                CYCLES: 12             DESC: load value in n16 into BC
            gameboy->reg.BC = fetch_word(gameboy);
            return cycles;
        case 0x02:
            // LD [BC], A   LENGTH: 1                CYCLES: 8              DESC: load value in E into byte pointed to by [BC]
            gameboy->MMU.write(gameboy->reg.BC, gameboy->reg.A);
            return cycles;
        case 0x06:
            // LD B, n8     LENGTH: 2                CYCLES: 8              DESC: load value n8 into B
            gameboy->reg.B = fetch_byte(gameboy);
            return cycles;
        case 0x0A:
            // LD A, [BC]   LENGTH: 1                CYCLES: 8              DESC: load value in byte pointed to by [BC] into A
            gameboy->reg.A = gameboy->MMU.read(gameboy->reg.BC);
            return cycles;
        case 0x0E:
            // LD C, n8     LENGTH: 2                CYCLES: 8              DESC: load value n8 into register C
            gameboy->reg.C = fetch_byte(gameboy);
            return cycles;
        case 0x11:
            // LD DE, n16   LENGTH: 3                CYCLES: 12             DESC: load value in n16 into DE
            gameboy->reg.DE = fetch_word(gameboy);
            return cycles;
        case 0x12:
            // LD [DE], A   LENGTH: 1                CYCLES: 8              DESC: load value in E into byte pointed to by [DE]
            gameboy->MMU.write(gameboy->reg.DE, gameboy->reg.A);
            return cycles;
        case 0x16:
            // LD D, n8     LENGTH: 2                CYCLES: 8              DESC: load value n8 into register D
            gameboy->reg.D = fetch_byte(gameboy);
            return cycles;
        case 0x1A:
            // LD A, [DE]   LENGTH: 1                CYCLES: 8              DESC: load value in byte pointed to by [DE] into A
            gameboy->reg.A = gameboy->MMU.read(gameboy->reg.DE);
            return cycles;
        case 0x1E:
            // LD E, n8     LENGTH: 2                CYCLES: 8              DESC: load value n8 into E
            gameboy->reg.E = fetch_byte(gameboy);
            return cycles;
        case 0x21:
            // LD HL, n16   LENGTH: 3                CYCLES: 12             DESC: load value n16 into register HL
            gameboy->reg.HL = fetch_word(gameboy);
            return cycles;
        case 0x22:
            // LD [HL+], A  LENGTH: 1                CYCLES:                DESC: load value in A into byte pointed to by HL and increment HL afterwards
            gameboy->MMU.write(gameboy->reg.HL, gameboy->reg.A);
            gameboy->reg.HL++;
            return cycles;
        case 0x32:
            // LD [HL-], A  LENGTH: 1                CYCLES:                DESC: load value in A into byte pointed to by HL and decrement HL afterwards
            gameboy->MMU.write(gameboy->reg.HL, gameboy->reg.A);
            gameboy->reg.HL--;
            return cycles;
        case 0x2A:
            // LD A, [HL+]  LENGTH: 1                CYCLES: 8              DESC: load value in  byte pointed to by HL into A and increment HL afterwards
            gameboy->reg.A = gameboy->MMU.read(gameboy->reg.HL);
            gameboy->reg.HL++;
            return cycles;
        case 0x3A:
            // LD A, [HL-]  LENGTH: 1                CYCLES: 8              DESC: load value in  byte pointed to by HL into A and decrement HL afterwards
            gameboy->reg.A = gameboy->MMU.read(gameboy->reg.HL);
            gameboy->reg.HL--;
            return cycles;
        case 0x31:
            // LD SP, n16   LENGTH: 3                CYCLES: 12             DESC: load value n16 into Stack Pointer
            gameboy->reg.SP = fetch_word(gameboy);
            return cycles;
        case 0x36:
            // LD [HL], n8  LENGTH: 2                CYCLES: 12             DESC: load value in n8 into byte pointed to in [HL]
            gameboy->MMU.write(gameboy->reg.HL, fetch_byte(gameboy));
            return cycles;
        case 0x3E:
            // LD A, n8     LENGTH: 2                CYCLES: 8              DESC: load value n8 into register A
            gameboy->reg.A = fetch_byte(gameboy);
            return cycles;
        case 0x44:
            // LD B, H      LENGTH: 1                CYCLES: 4              DESC: load value in register H into register B
            gameboy->reg.B = gameboy->reg.H;
            return cycles;
        case 0x46:
            // LD B, [HL]   LENGTH: 1                CYCLES: 8              DESC: load value in [HL] into B 
            gameboy->reg.B = gameboy->MMU.read(gameboy->reg.HL);
            return cycles;
        case 0x47:
            // LD B, A      LENGTH: 1                CYCLES: 4              DESC: load value in A into B
            gameboy->reg.B = gameboy->reg.A;
            return cycles;
        case 0x48:
            // LD C, B      LENGTH: 1                CYCLES: 4              DESC: load value in B into C
            gameboy->reg.C = gameboy->reg.B;
            return cycles;
        case 0x4D:
            // LD C, L      LENGTH: 1                CYCLES: 4              DESC: load value in L into C
            gameboy->reg.C = gameboy->reg.L;
            return cycles;
        case 0x4E:
            // LD C, [HL]   LENGTH: 1                CYCLES: 8              DESC: load value in [HL] into C
            gameboy->reg.C = gameboy->MMU.read(gameboy->reg.HL);
            return cycles;
        case 0x4F:
            // LD C, A      LENGTH: 1                CYCLES: 4              DESC: load value in register A into register C
            gameboy->reg.C = gameboy->reg.A;
            return cycles;
        case 0x52:
            // LD D, D      LENGTH: 1                CYCLES: 4              DESC: load value in register D into register D
            gameboy->reg.D = gameboy->reg.D;
            return cycles;
        case 0x53:
            // LD D, E      LENGTH: 1                CYCLES: 4              DESC: load value in register E into register D
            gameboy->reg.D = gameboy->reg.E;
            return cycles;
        case 0x54:
            // LD D, H      LENGTH: 1                CYCLES: 4              DESC: load value in register H into register D
            gameboy->reg.D = gameboy->reg.H;
            return cycles;
        case 0x56:
            // LD D, [HL]   LENGTH: 1                CYCLES: 8              DESC: load value in  byte pointed to by HL into D
            gameboy->reg.D = gameboy->MMU.read(gameboy->reg.HL);
            return cycles;
        case 0x57:
            // LD D, A      LENGTH: 1                CYCLES: 4              DESC: load value in register A into register D
            gameboy->reg.D = gameboy->reg.A;
            return cycles;
        case 0x5C:
            // LD E, H      LENGTH: 1                CYCLES: 4              DESC: load value in H into register E
            gameboy->reg.E = gameboy->reg.H;
            return cycles;
        case 0x5D:
            // LD E, L      LENGTH: 1                CYCLES: 4              DESC: load value in L into E
            gameboy->reg.E = gameboy->reg.L;
            return cycles;
        case 0x5E:
            // LD E, [HL]   LENGTH: 1                CYCLES: 8              DESC: load value in byte pointed to by HL into E
            gameboy->reg.E = gameboy->MMU.read(gameboy->reg.HL);
            return cycles;
        case 0x5F:
            // LD E, A      LENGTH: 1                CYCLES: 4              DESC: load value in A into register E
            gameboy->reg.E = gameboy->reg.A;
            return cycles;
        case 0x60:
            // LD H, B      LENGTH: 1                CYCLES: 4              DESC: load value in B into register H
            gameboy->reg.H = gameboy->reg.B;
            return cycles;
        case 0x61:
            // LD H, C      LENGTH: 1                CYCLES: 4              DESC: load value in C into register H
            gameboy->reg.H = gameboy->reg.C;
            return cycles;
        case 0x62:
            // LD H, D      LENGTH: 1                CYCLES: 4              DESC: load value in D into register H
            gameboy->reg.H = gameboy->reg.D;
            return cycles;
        case 0x67:
            // LD H, A      LENGTH: 1                CYCLES: 4              DESC: load value in A into register H
            gameboy->reg.H = gameboy->reg.A;
            return cycles;
        case 0x69:
            // LD L, C      LENGTH: 1                CYCLES: 4              DESC: load value in C into L
            gameboy->reg.L = gameboy->reg.C;
            return cycles;
        case 0x6B:
            // LD L, E      LENGTH: 1                CYCLES: 4              DESC: load value in E into L
            gameboy->reg.L = gameboy->reg.E;
            return cycles;
        case 0x6E:
            // LD L, [HL]   LENGTH: 1                CYCLES: 8              DESC: load value in byte pointed to by HL into L
            gameboy->reg.L = gameboy->MMU.read(gameboy->reg.HL);
            return cycles;
        case 0x6F:
            // LD L, A      LENGTH: 1                CYCLES: 4              DESC: load value in A into L
            gameboy->reg.L = gameboy->reg.A;
            return cycles;
        case 0x70:
            // LD [HL], B   LENGTH: 1                CYCLES: 8              DESC: load B into [HL]
            gameboy->MMU.write(gameboy->reg.HL, gameboy->reg.B);
            return cycles;
        case 0x71:
            // LD [HL], C   LENGTH: 1                CYCLES: 8              DESC: load C into [HL]
            gameboy->MMU.write(gameboy->reg.HL, gameboy->reg.C);
            return cycles;
        case 0x72:
            // LD [HL], D   LENGTH: 1                CYCLES: 8              DESC: load D into [HL]
            gameboy->MMU.write(gameboy->reg.HL, gameboy->reg.D);
            return cycles;
        case 0x73:
            // LD [HL], E   LENGTH: 1                CYCLES: 8              DESC: load E into [HL]
            gameboy->MMU.write(gameboy->reg.HL, gameboy->reg.E);
            return cycles;
        case 0x77:
            // LD [HL], A   LENGTH: 1                CYCLES: 8              DESC: load A into [HL]
            gameboy->MMU.write(gameboy->reg.HL, gameboy->reg.A);
            return cycles;
        case 0x78:
            // LD A, B      LENGTH: 1                CYCLES: 4              DESC: load value in B into A
            gameboy->reg.A = gameboy->reg.B;
            return cycles;
        case 0x79:
            // LD A, C      LENGTH: 1                CYCLES: 4              DESC: load value in C into A
            gameboy->reg.A = gameboy->reg.C;
            return cycles;
        case 0x7A:
            // LD A, D      LENGTH: 1                CYCLES: 4              DESC: load value in D into A
            gameboy->reg.A = gameboy->reg.D;
            return cycles;
        case 0x7B:
            // LD A, E      LENGTH: 1                CYCLES: 4              DESC: load value in E into A
            gameboy->reg.A = gameboy->reg.E;
            return cycles;
        case 0x7C:
            // LD A, H      LENGTH: 1                CYCLES: 4              DESC: load value in H into A
            gameboy->reg.A = gameboy->reg.H;
            return cycles;
        case 0x7D:
            // LD A, L      LENGTH: 1                CYCLES: 4              DESC: load value in L into A
            gameboy->reg.A = gameboy->reg.L;
            return cycles;
        case 0x7E:
            // LD A, [HL]   LENGTH: 1                CYCLES: 8              DESC: load value in  byte pointed to by HL into A
            gameboy->reg.A = gameboy->MMU.read(gameboy->reg.HL);
            return cycles;
        case 0x7F:
            // LD A, A      LENGTH: 1                CYCLES: 4              DESC: load value in A into A
            gameboy->reg.A = gameboy->reg.A;
            return cycles;
        case 0xE0: {
            // LDH [a8], A  LENGTH  2                CYCLES: 12             DESC: load value in register A into byte at address $FF00 + a8
            uint16_t a8 = fetch_byte(gameboy) + hram_offset;
            gameboy->MMU.write(a8, gameboy->reg.A);
            return cycles;
        }
        case 0xE2: 
            // LDH [C], A  LENGTH 1                  CYCLES: 8              DESC: load value in register A into byte at address $FF00 + C
            gameboy->MMU.write(gameboy->reg.C + hram_offset, gameboy->reg.A);
            return cycles;
        case 0xEA: {
            // LD [a16], A  LENGTH: 3                CYCLES: 16             DESC: load value in A into byte at address a16#
            uint16_t a16 = fetch_word(gameboy);
            gameboy->MMU.write(a16, gameboy->reg.A);
            return cycles;
        }
        case 0xF0: {
            // LDH A, [a8]  LENGTH  2                CYCLES: 12             DESC: load value in byte at address $FF00 + a8 into register A
            uint16_t a8 = fetch_byte(gameboy) + hram_offset;
            gameboy->reg.A = gameboy->MMU.read(a8);
            return cycles;
        }
        case 0xF2: 
            // LDH A, [C]   LENGTH 1                  CYCLES: 8              DESC: load value in byte at address $FF00 + C into register A
            gameboy->reg.A = gameboy->MMU.read(hram_offset + gameboy->reg.C);
            return cycles;
        case 0xFA: {
            // LD A, [a16]  LENGTH: 3                CYCLES: 16             DESC: load value in byte at address a16 into register A
            uint16_t a16 = fetch_word(gameboy);
            gameboy->reg.A = gameboy->MMU.read(a16);
            return cycles;
        }


        //* ---------------------------------------------CP---------------------------------------------
        case 0xB9: {
            // CP A, C      LENGTH: 1                CYCLES: 4              DESC: compare A and C, subtract C from A, set flags, discard result
            uint8_t result = gameboy->reg.A - gameboy->reg.C;

            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, (gameboy->reg.A & 0x0F) < (gameboy->reg.C & 0x0F), gameboy->reg.F);
            set_flag(Flag::C, (gameboy->reg.C > gameboy->reg.A), gameboy->reg.F);
            set_flag(Flag::Z, result == 0, gameboy->reg.F);
            return cycles;
        }
        case 0xBE: {
            // CP A, [HL]   LENGTH: 1                CYCLES: 8              DESC: compare A and [HL], subtract [HL] from A, set flags, discard result
            uint8_t byte = gameboy->MMU.read(gameboy->reg.HL);
            uint8_t result = gameboy->reg.A - byte;

            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, (gameboy->reg.A & 0x0F) < (byte & 0x0F), gameboy->reg.F);
            set_flag(Flag::C, (byte > gameboy->reg.A), gameboy->reg.F);
            set_flag(Flag::Z, result == 0, gameboy->reg.F);
            return cycles;
        }
        case 0xFE: {
            // CP A, n8     LENGTH: 2                CYCLES: 8              DESC: compare register A and n8, subtract n8 from register A, set flags, discard result
            uint8_t n8 = fetch_byte(gameboy);

            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, (gameboy->reg.A & 0x0F) < (n8 & 0x0F), gameboy->reg.F);
            set_flag(Flag::C, (n8 > gameboy->reg.A), gameboy->reg.F);
            set_flag(Flag::Z, (gameboy->reg.A - n8) == 0, gameboy->reg.F);
            return cycles;
        }


        //* ---------------------------------------------CALL---------------------------------------------
        case 0xCD: {
            // CALL n16     LENGTH: 3                 CYCLES: 6               DESC: push inst after call to stack then implicit jp n16
            uint16_t a16 = fetch_word(gameboy);
            uint16_t return_address = gameboy->reg.PC;
            push_word(gameboy, return_address);
            gameboy->reg.PC = a16;
            return cycles;
        }


        //* ---------------------------------------------RST---------------------------------------------
        case 0xC7: {
            // RST $00     LENGTH: 1                 CYCLES: 16               DESC: push inst after call to stack then implicit jp $00
            uint16_t return_address = gameboy->reg.PC;
            push_word(gameboy, return_address);
            gameboy->reg.PC = 0x0000;
            return cycles;
        }
        case 0xD7: {
            // RST $10     LENGTH: 1                 CYCLES: 16               DESC: push inst after call to stack then implicit jp $10
            uint16_t return_address = gameboy->reg.PC;
            push_word(gameboy, return_address);
            gameboy->reg.PC = 0x0010;
            return cycles;
        }
        case 0xE7: {
            // RST $20     LENGTH: 1                 CYCLES: 16               DESC: push inst after call to stack then implicit jp $20
            uint16_t return_address = gameboy->reg.PC;
            push_word(gameboy, return_address);
            gameboy->reg.PC = 0x0020;
            return cycles;
        }
        case 0xF7: {
            // RST $30     LENGTH: 1                 CYCLES: 16               DESC: push inst after call to stack then implicit jp $30
            uint16_t return_address = gameboy->reg.PC;
            push_word(gameboy, return_address);
            gameboy->reg.PC = 0x0030;
            return cycles;
        }
        case 0xCF: {
            // RST $08     LENGTH: 1                 CYCLES: 16               DESC: push inst after call to stack then implicit jp $08
            uint16_t return_address = gameboy->reg.PC;
            push_word(gameboy, return_address);
            gameboy->reg.PC = 0x0008;
            return cycles;
        }
        case 0xDF: {
            // RST $18     LENGTH: 1                 CYCLES: 16               DESC: push inst after call to stack then implicit jp $18
            uint16_t return_address = gameboy->reg.PC;
            push_word(gameboy, return_address);
            gameboy->reg.PC = 0x0018;
            return cycles;
        }
        case 0xFF: {
            // RST $38     LENGTH: 1                 CYCLES: 16               DESC: push inst after call to stack then implicit jp $38
            uint16_t return_address = gameboy->reg.PC;
            push_word(gameboy, return_address);
            gameboy->reg.PC = 0x0038;
            return cycles;
        }



        //* ---------------------------------------------RET---------------------------------------------
        case 0xC8:
            // RET Z        LENGTH: 1                CYCLES: 20              DESC: Return from subroutine if Z
            if(get_flag(Flag::Z, gameboy->reg.F)) {
                gameboy->reg.PC = pop_word(gameboy);
                return cycles;
            }
            return 8;
        case 0xC0:
            // RET NZ       LENGTH: 1                CYCLES: 20              DESC: Return from subroutine if NZ
            if(!get_flag(Flag::Z, gameboy->reg.F)) {
                gameboy->reg.PC = pop_word(gameboy);
                return cycles;
            }
            return 8;
        case 0xC9:
            // RET          LENGTH: 1                CYCLES: 16              DESC: Return from subroutine
            gameboy->reg.PC = pop_word(gameboy);
            return cycles;
        case 0xD0:
            // RET NC       LENGTH: 1                CYCLES: 20              DESC: Return from subroutine if NC
            if(!get_flag(Flag::C, gameboy->reg.F)) {
                gameboy->reg.PC = pop_word(gameboy);
                return cycles;
            }
            return 8;
        case 0xD9:
            // RETI         LENGTH: 1                CYCLES: 16              DESC: Return from subroutine and enable interrupts
            gameboy->reg.PC = pop_word(gameboy);
            gameboy->reg.IME = true;
            return cycles;


        //* ---------------------------------------------PUSH---------------------------------------------
        case 0xC5:
            // PUSH BC      Length: 1                CYCLES: 16              DESC: Push BC to stack 
            push_word(gameboy, gameboy->reg.BC);
            return cycles;
        case 0xD5:
            // PUSH DE      Length: 1                CYCLES: 16              DESC: Push DE to stack 
            push_word(gameboy, gameboy->reg.DE);
            return cycles;
        case 0xE5:
            // PUSH HL      Length: 1                CYCLES: 16              DESC: Push HL to stack 
            push_word(gameboy, gameboy->reg.HL);
            return cycles;
        case 0xF5:
            // PUSH AF      Length: 1                CYCLES: 16              DESC: Push AF to stack 
            push_word(gameboy, gameboy->reg.AF);
            return cycles;


        //* ---------------------------------------------POP---------------------------------------------
        case 0xC1:
            // POP BC       LENGTH: 1                CYCLES: 12              DESC: Pop BC from stack
            gameboy->reg.BC = pop_word(gameboy);
            return cycles;
        case 0xD1:
            // POP DE       LENGTH: 1                CYCLES: 12              DESC: Pop DE from stack
            gameboy->reg.DE = pop_word(gameboy);
            return cycles;
        case 0xE1:
            // POP HL       LENGTH: 1                CYCLES: 12              DESC: Pop HL from stack
            gameboy->reg.HL = pop_word(gameboy);
            return cycles;
        case 0xF1:
            // POP AF       LENGTH: 1                CYCLES: 12              DESC: Pop AF from stack
            gameboy->reg.AF = pop_word(gameboy) & 0xFFF0;
            return cycles;


        //* ---------------------------------------------JP---------------------------------------------
        case 0xC2: 
            // JP NZ a16     LENGTH: 3                CYCLES: 16/12           DESC: jump to adress n16 if NZ
            if(!get_flag(Flag::Z, gameboy->reg.F)){
                gameboy->reg.PC = fetch_word(gameboy);
                return cycles;
            }
            gameboy->reg.PC += 2;
            return 12;
        case 0xC3:
            // JP a16       LENGTH: 3                CYCLES: 16              DESC: jump to adress n16
            gameboy->reg.PC = fetch_word(gameboy);
            return cycles;
        case 0xCA: 
            // JP Z a16     LENGTH: 3                CYCLES: 16/12           DESC: jump to adress n16 if Z
            if(get_flag(Flag::Z, gameboy->reg.F)){
                gameboy->reg.PC = fetch_word(gameboy);
                return cycles;
            }
            gameboy->reg.PC += 2;
            return 12;
        case 0xE9:
            // JP HL        LENGTH: 1                CYCLES: 4               DESC: jump to adress HL
            gameboy->reg.PC = gameboy->reg.HL;
            return cycles;


        //* ---------------------------------------------JR---------------------------------------------
        case 0x18: {
            // JR e8        LENGTH: 2                 CYCLES: 12             DESC: relative jump 
            gameboy->reg.PC += static_cast<int8_t>(fetch_byte(gameboy));
            return cycles;
        }
        case 0x20: {
            // JR NZ e8     LENGTH: 2                 CYCLES: 12/8           DESC: relative jump if NZ
            int8_t offset = static_cast<int8_t>(fetch_byte(gameboy));
            if(!get_flag(Flag::Z, gameboy->reg.F)) {
                gameboy->reg.PC += offset;
                return cycles;
            }
            return 8;
        }
        case 0x28: {
            // JR Z  e8     LENGTH: 2                 CYCLES: 12/8           DESC: relative jump if Z
            int8_t offset = static_cast<int8_t>(fetch_byte(gameboy));
            if(get_flag(Flag::Z, gameboy->reg.F)) {
                gameboy->reg.PC += offset;
                return cycles;
            }
            return 8;
        }
        case 0x30: {
            // JR NC e8     LENGTH: 2                 CYCLES: 12/8           DESC: relative jump if NC 
            int8_t offset = static_cast<int8_t>(fetch_byte(gameboy));
            if(!get_flag(Flag::C, gameboy->reg.F)) {
                gameboy->reg.PC += offset;
                return cycles;
            }
            return 8;
        }
        case 0x38: {
            // JR C e8      LENGTH: 2                 CYCLES: 12/8           DESC: relative jump if C 
            int8_t offset = static_cast<int8_t>(fetch_byte(gameboy));
            if(get_flag(Flag::C, gameboy->reg.F)) {
                gameboy->reg.PC += offset;
                return cycles;
            }
            return 8;
        }


        //* ---------------------------------------------RR---------------------------------------------
        case 0x1F: {
            // RRA
            bool carry_flag_old = get_flag(Flag::C, gameboy->reg.F);
            bool carry_flag_new = ((gameboy->reg.A & 0x01) != 0);
            
            gameboy->reg.A >>= 1;

            if (carry_flag_old) {
                gameboy->reg.A |= 0x80;
            }

            set_flag(Flag::Z, false, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::C, carry_flag_new, gameboy->reg.F);
            return cycles;
        }

        default:
            #ifndef DEBUG
            SDL_Log("<ERROR> Invalid or unimplemented opcode: 0x%X\n", opcode);
            #endif
            gameboy->reg.PC += opcode_lengths[opcode];
            return cycles;
    }

    return cycles;
}