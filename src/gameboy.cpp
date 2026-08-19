#include <gameboy.h>

#ifndef DEBUG
    #define DEBUG
#endif

#ifdef DEBUG
// print debug output for gameboy opcodes into file
bool emulate_instructions_debug_output(gameboy_t& gameboy, const char* debug_file_name) 
{
    static int times_failed = 0;
    uint8_t opcode = gameboy.MMU.read(gameboy.reg.PC);
    FILE* debug_output_file = fopen(debug_file_name, "a");
    uint8_t length = opcode_lengths.at(opcode);

    gameboy.debug_lines++;

    if(gameboy.opcode_prefix) 
    {
        fprintf(debug_output_file, "Line: %lld, Opcode: 0x%02X, Adress: 0x%04X, Length: 1 Byte,  ", gameboy.debug_lines, opcode, gameboy.reg.PC);

        switch(opcode) 
        {
            // SLA
            case 0x23:
                fprintf(debug_output_file, "Desc: SLA E");
                break;
            // RES
            case 0x87:
                fprintf(debug_output_file, "Desc: RES 0, A");
                break;

            default:
                fprintf(debug_output_file, "Desc: unknown or unimplemented opcode");
                times_failed++;
                if(times_failed >= 3) {
                    fprintf(debug_output_file, ", PREFIXED\n");
                    fclose(debug_output_file);
                    return false;
                }
                break;
        }
        
        fprintf(debug_output_file, ", PREFIXED\n");
        fclose(debug_output_file);
        return true;
    }
    
    fprintf(debug_output_file, "Line: %lld, Opcode: 0x%02X, Adress: 0x%04X, Length: %d Bytes, ", gameboy.debug_lines, opcode, gameboy.reg.PC, length);

    switch(opcode) 
    {
        // miscellaneous
        case 0x00:
            fprintf(debug_output_file, "Desc: NOP\n");
            break;
        case 0x2F:
            fprintf(debug_output_file, "Desc: CPL\n");
            break;

        // PREFIX
        case 0xCB: 
            fprintf(debug_output_file, "Desc: PREFIX\n");
            break;

        // INC
        case 0x03:
            fprintf(debug_output_file, "Desc: INC BC\n");
            break;
        case 0x04:
            fprintf(debug_output_file, "Desc: INC B\n");
            break;
        case 0x23:
            fprintf(debug_output_file, "Desc: INC HL\n");
            break;
        case 0x3C:
            fprintf(debug_output_file, "Desc: INC A\n");
            break;
        case 0x0C:
            fprintf(debug_output_file, "Desc: INC C\n");
            break;

        // DEC
        case 0x05:
            fprintf(debug_output_file, "Desc: DEC B\n");
            break;
        case 0x0B:
            fprintf(debug_output_file, "Desc: DEC BC\n");
            break;

        // ADD
        case 0x19:
            fprintf(debug_output_file, "Desc: ADD HL, DE\n");
            break;      
        
        // AND
        case 0xE6:
            fprintf(debug_output_file, "Desc: AND A, n8\n");
            break;       
            
        // OR
        case 0xB0:
            fprintf(debug_output_file, "Desc: OR A, B\n");
            break; 
        case 0xB1:
            fprintf(debug_output_file, "Desc: OR A, C\n");
            break; 

        // XOR
        case 0xAF:
            fprintf(debug_output_file, "Desc: XOR A, A\n");
            break;  

        // LD
        case 0x01:
            fprintf(debug_output_file, "Desc: LD BC, n16\n");
            break;
        case 0x02:
            fprintf(debug_output_file, "Desc: LD [BC], A\n");
            break;
        case 0x06:
            fprintf(debug_output_file, "Desc: LD B, n8\n");
            break;
        case 0x0A:
            fprintf(debug_output_file, "Desc: LD A, [BC]\n");
            break;
        case 0x0E:
            fprintf(debug_output_file, "Desc: LD C, n8\n");
            break;
        case 0x12:
            fprintf(debug_output_file, "Desc: LD [DE], A\n");
            break;
        case 0x16:
            fprintf(debug_output_file, "Desc: LD D, n8\n");
            break;
        case 0x21:
            fprintf(debug_output_file, "Desc: LD HL, n16\n");
            break;
        case 0x22:
            fprintf(debug_output_file, "Desc: LD [HL+], A\n");
            break;
        case 0x2A:
            fprintf(debug_output_file, "Desc: LD A, [HL+]\n");
            break;
        case 0x31:
            fprintf(debug_output_file, "Desc: LD SP, n16\n");
            break;
        case 0x3E:
            fprintf(debug_output_file, "Desc: LD A, n8\n");
            break;
        case 0x44:
            fprintf(debug_output_file, "Desc: LD B, H\n");
            break;
        case 0x4F:
            fprintf(debug_output_file, "Desc: LD C, A\n");
            break;
        case 0x53:
            fprintf(debug_output_file, "Desc: LD D, E\n");
            break;
        case 0x56:
            fprintf(debug_output_file, "Desc: LD D, [HL]\n");
            break;
        case 0x57:
            fprintf(debug_output_file, "Desc: LD D, A\n");
            break;
        case 0x5C:
            fprintf(debug_output_file, "Desc: LD E, H\n");
            break;
        case 0x5E:
            fprintf(debug_output_file, "Desc: LD E, [HL]\n");
            break;
        case 0x5F:
            fprintf(debug_output_file, "Desc: LD E, A\n");
            break;
        case 0x60:
            fprintf(debug_output_file, "Desc: LD H, B\n");
            break;
        case 0x73:
            fprintf(debug_output_file, "Desc: LD [HL], E\n");
            break;
        case 0x78:
            fprintf(debug_output_file, "Desc: LD A, B\n");
            break;
        case 0x79:
            fprintf(debug_output_file, "Desc: LD A, C\n");
            break;
        case 0x7A:
            fprintf(debug_output_file, "Desc: LD A, D\n");
            break;
        case 0xE0:
            fprintf(debug_output_file, "Desc: LDH [a8], A\n");
            break;
        case 0xE2:
            fprintf(debug_output_file, "Desc: LDH [C], A\n");
            break;
        case 0xEA:
            fprintf(debug_output_file, "Desc: LD [a16], A\n");
            break;
        case 0xF0:
            fprintf(debug_output_file, "Desc: LDH A, [a8]\n");
            break;
        case 0xF2:
            fprintf(debug_output_file, "Desc: LDH A, [C]\n");
            break;
        case 0xFA:
            fprintf(debug_output_file, "Desc: LD A, [a16]\n");
            break;

        // CP
        case 0xFE:
            fprintf(debug_output_file, "Desc: CP A, n8\n");
            break;

        // CALL
        case 0xCD:
            fprintf(debug_output_file, "Desc: CALL n16\n");
            break;

        // RST
        case 0xCF:
            fprintf(debug_output_file, "Desc: RST 0x0008\n");
            break;
        case 0xDF:
            fprintf(debug_output_file, "Desc: RST 0x0018\n");
            break;
        case 0xFF:
            fprintf(debug_output_file, "Desc: RST 0x0038\n");
            break;

        // RET
        case 0xC9:
            fprintf(debug_output_file, "Desc: RET\n");
            break;
        case 0xD0:
            fprintf(debug_output_file, "Desc: RET NC\n");
            break;

        // PUSH
        case 0xC5:
            fprintf(debug_output_file, "Desc: POP BC\n");
            break;
        case 0xD5:
            fprintf(debug_output_file, "Desc: POP DE\n");
            break;
        case 0xE5:
            fprintf(debug_output_file, "Desc: POP HL\n");
            break;
        case 0xF5:
            fprintf(debug_output_file, "Desc: POP AF\n");
            break;
        
        // POP
        case 0xE1:
            fprintf(debug_output_file, "Desc: POP HL\n");
            break;

        // JP
        case 0xC3:
            fprintf(debug_output_file, "Desc: JP n16\n");
            break;
        case 0xCA:
            fprintf(debug_output_file, "Desc: JP Z n16\n");
            break;
        case 0xE9:
            fprintf(debug_output_file, "Desc: JP HL\n");
            break;

        // JR 
        case 0x20:
            fprintf(debug_output_file, "Desc: JR NZ e8\n");
            break;
        
        default:
            fprintf(debug_output_file, "Desc: unknown or unimplemented opcode\n");
            times_failed++;
            if(times_failed >= 3) {
                fclose(debug_output_file);
                return false;
            }
            break;
    }

    fclose(debug_output_file);
    return true;
}
#endif

// TODO: implement all opcodes

// emulate gameboy opcodes and return T-cycles
int emulate_instructions(gameboy_t* gameboy) 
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
            //* ---------------------------------------------SLA---------------------------------------------
            case 0x23: {
                // SLA E                                                    DESC: shift all bits of E left by one, most significant bit gets masked off into flag C
                bool carry_flag = (gameboy->reg.E & 0x80) >> 7;
                gameboy->reg.E = (gameboy->reg.E << 1) & 0xFF;

                set_flag(Flag::C, carry_flag, gameboy->reg.F);
                set_flag(Flag::Z, gameboy->reg.E == 0, gameboy->reg.F);
                set_flag(Flag::H, false, gameboy->reg.F);
                set_flag(Flag::N, false, gameboy->reg.F);
                break;
            }
            //* ---------------------------------------------RES---------------------------------------------
            case 0x87:
                // RES 0, A                                                 DESC: set bit 0 of reg A to 0
                gameboy->reg.A &= ~(1 << 0);
                break;

            default: 
                #ifndef DEBUG
                    SDL_Log("Unimplemented prefixed opcode: 0x%02X\n", opcode);
                #endif
                return cycles_prefixed;
        }
    }

    switch(opcode) 
    {
        //* ---------------------------------------------miscellaneous---------------------------------------------
        case 0x00:
            // NOP          LENGTH: 1               CYCLES: 4                DESC: Does nothing
            return cycles;
        case 0x2F:
            // CPL          LENGTH: 1               CYCLES: 4                DESC: inverts register A (bitwisse not)  
            gameboy->reg.A = ~gameboy->reg.A;
            return cycles;


        // PREFIX
        case 0xCB:
            gameboy->opcode_prefix = true;
            return cycles;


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
        case 0x23:
            // INC HL       LENGTH: 1                CYCLES: 8               DESC: increments HL
            gameboy->reg.HL++;
            return cycles;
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


        //* ---------------------------------------------DEC---------------------------------------------
        case 0x05: {
            // DEC B       LENGTH: 1                CYCLES: 8               DESC: decrements B
            bool half_carry = ((gameboy->reg.B & 0x0F) == 0);
            gameboy->reg.B--;

            set_flag(Flag::Z, gameboy->reg.B == 0, gameboy->reg.F);
            set_flag(Flag::N, true, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            return cycles;
        }
        case 0x0B:
            // DEC BC        LENGTH: 1                CYCLES: 4               DESC: decrements BC
            gameboy->reg.BC--;
            return cycles;


        //* ---------------------------------------------ADD--------------------------------------------- 
        case 0x19: {
            // ADD HL, DE   LENGTH: 1                CYCLES: 8              DESC: add register DE to register HL
            uint32_t result = static_cast<uint32_t>(gameboy->reg.HL) + gameboy->reg.DE; 
            // overflow from 11th bit
            bool half_carry = (gameboy->reg.HL & 0x0FFF) + (gameboy->reg.DE & 0x0FFF) > 0x0FFF;
            // overflow from 15th bit
            bool carry = result > 0xFFFF;

            set_flag(Flag::C, carry, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::H, half_carry, gameboy->reg.F);
            
            gameboy->reg.HL = static_cast<uint16_t>(result);
            return cycles;
        }

        //* ---------------------------------------------AND---------------------------------------------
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
            set_flag(Flag::C, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            return cycles;
        case 0xB1:
            // OR A, C      LENGTH: 1               CYCLES: 4               DESC: Set A to the bitwise OR with C
            gameboy->reg.A |= gameboy->reg.C;
            set_flag(Flag::C, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
            return cycles;
            

        //* ---------------------------------------------XOR---------------------------------------------
        case 0xAF:
            // XOR A, A     LENGTH: 1               CYCLES: 4               DESC: Set A to the bitwise XOR with itself
            gameboy->reg.A ^= gameboy->reg.A;
            set_flag(Flag::C, false, gameboy->reg.F);
            set_flag(Flag::H, false, gameboy->reg.F);
            set_flag(Flag::N, false, gameboy->reg.F);
            set_flag(Flag::Z, gameboy->reg.A == 0, gameboy->reg.F);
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
        case 0x12:
            // LD [BC], A   LENGTH: 1                CYCLES: 8              DESC: load value in E into byte pointed to by [BC]
            gameboy->MMU.write(gameboy->reg.DE, gameboy->reg.A);
            return cycles;
        case 0x16:
            // LD D, n8     LENGTH: 2                CYCLES: 8              DESC: load value n8 into register D
            gameboy->reg.D = fetch_byte(gameboy);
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
        case 0x2A:
            // LD A, [HL+]  LENGTH: 1                CYCLES: 8              DESC: load value in  byte pointed to by HL into A and increment HL afterwards
            gameboy->reg.A = gameboy->MMU.read(gameboy->reg.HL);
            gameboy->reg.HL++;
            return cycles;
        case 0x31:
            // LD SP, n16   LENGTH: 3                CYCLES: 12             DESC: load value n16 into Stack Pointer
            gameboy->reg.SP = fetch_word(gameboy);
            return cycles;
        case 0x3E:
            // LD A, n8      LENGTH: 2               CYCLES: 8              DESC: load value n8 into register A
            gameboy->reg.A = fetch_byte(gameboy);
            return cycles;
        case 0x44:
            // LD B, H      LENGTH: 1                CYCLES: 4              DESC: load value in register H into register B
            gameboy->reg.B = gameboy->reg.H;
            return cycles;
        case 0x4F:
            // LD C, A      LENGTH: 1                CYCLES: 4              DESC: load value in register A into register C
            gameboy->reg.C = gameboy->reg.A;
            return cycles;
        case 0x53:
            // LD D, E      LENGTH: 1                CYCLES: 4              DESC: load value in register E into register D
            gameboy->reg.D = gameboy->reg.E;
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
        case 0x5E:
            // LD E, [HL]   LENGTH: 1                CYCLES: 8              DESC: load value in  byte pointed to by HL into E
            gameboy->reg.E = gameboy->MMU.read(gameboy->reg.HL);
            return cycles;
        case 0x5F:
            // LD E, A      LENGTH: 1                CYCLES: 4              DESC: load value in A into register E
            gameboy->reg.E = gameboy->reg.A;
            return cycles;
        case 0x60:
            // LD H, B      LENGTH: 1                CYCLES: 4              DESC: load value in B into register H
            gameboy->reg.H =  gameboy->reg.B;
            return cycles;
        case 0x73:
            // LD [HL], E   LENGTH: 1                CYCLES: 8              DESC: load value in E into byte pointed to in [HL]
            gameboy->MMU.write(gameboy->reg.HL, gameboy->reg.E);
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
        case 0xFE: {
            // CP A, n8     LENGTH: 2                CYCLES: 8              DESC: compare register A and n8, subtract n8 from register A, set flags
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
        case 0xCF: {
            // RST $08     LENGTH: 1                 CYCLES: 16               DESC: push inst after call to stack then implicit jp $08
            uint16_t return_address = gameboy->reg.PC + 1;
            push_word(gameboy, return_address);
            gameboy->reg.PC = 0x0008;
            return cycles;
        }
        case 0xDF: {
            // RST $18     LENGTH: 1                 CYCLES: 16               DESC: push inst after call to stack then implicit jp $18
            uint16_t return_address = gameboy->reg.PC + 1;
            push_word(gameboy, return_address);
            gameboy->reg.PC = 0x0018;
            return cycles;
        }
        case 0xFF: {
            // RST $38     LENGTH: 1                 CYCLES: 16               DESC: push inst after call to stack then implicit jp $38
            uint16_t return_address = gameboy->reg.PC + 1;
            push_word(gameboy, return_address);
            gameboy->reg.PC = 0x0038;
            return cycles;
        }


        //* ---------------------------------------------RET---------------------------------------------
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
            gameboy->reg.PC++;
            return 8;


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
        case 0xE1:
            // POP HL       LENGTH: 1                CYCLES: 12              DESC: Pop HL from stack
            gameboy->reg.HL = pop_word(gameboy);
            return cycles;


        //* ---------------------------------------------JP---------------------------------------------
        case 0xC3:
            // JP a16       LENGTH: 3                CYCLES: 16              DESC: jump to adress n16
            gameboy->reg.PC = fetch_word(gameboy);
            return cycles;
        case 0xCA: 
            // JP Z a16     LENGTH: 3                CYCLES: 16/12           DESC: jump to adress n16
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
        case 0x20: 
            // JR NZ e8     LENGTH: 2                 CYCLES: 12/8           DESC: relative jump if not Z 
            if(!get_flag(Flag::Z, gameboy->reg.F)) {
                int8_t offset = fetch_byte(gameboy);
                gameboy->reg.PC += offset;
                return cycles;
            }
            gameboy->reg.PC++;
            return 8;


        default:
            #ifndef DEBUG
            SDL_Log("<ERROR> Invalid or unimplemented opcode: 0x%X\n", opcode);
            #endif
            gameboy->reg.PC += opcode_lengths[opcode];
            return cycles;
    }
}