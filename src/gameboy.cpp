#include <gameboy.h>

#ifdef DEBUG
// print debug outupt for gameboy opcodes into file
bool emulate_instructions_debug_output(gameboy_t& gameboy, const char* debug_file_name) 
{
    static int times_failed = 0;
    uint8_t opcode = gameboy.MMU.read(gameboy.registers.PC);
    FILE* debug_output_file = fopen(debug_file_name, "a");
    
    fprintf(debug_output_file, "Opcode: 0x%02X, Adress: 0x%04X, Length: ", opcode, gameboy.registers.PC);

    switch(opcode) 
    {
        // miscellaneous
        case 0x00:
            fprintf(debug_output_file, "%d Bytes, Desc: NOP\n", 1);
            break;
        case 0x2F:
            fprintf(debug_output_file, "%d Bytes, Desc: CPL\n", 1);
            break;

        // INC
        case 0x03:
            fprintf(debug_output_file, "%d Bytes, Desc: INC BC\n", 1);
            break;
        case 0x04:
            fprintf(debug_output_file, "%d Bytes, Desc: INC B\n", 1);
            break;
        case 0x3C:
            fprintf(debug_output_file, "%d Bytes, Desc: INC A\n", 1);
            break;

        // LD
        case 0x02:
            fprintf(debug_output_file, "%d Bytes, Desc: LD [BC], A\n", 1);
            break;
        case 0x16:
            fprintf(debug_output_file, "%d Bytes, Desc: LD B, r8\n", 1);
            break;
        case 0x5C:
            fprintf(debug_output_file, "%d Bytes, Desc: LD E, H\n", 1);
            break;
        case 0x5F:
            fprintf(debug_output_file, "%d Bytes, Desc: LD E, A\n", 1);
            break;
        case 0x60:
            fprintf(debug_output_file, "%d Bytes, Desc: LD H, B\n", 1);
            break;
        case 0x73:
            fprintf(debug_output_file, "%d Bytes, Desc: LD [HL], E\n", 1);
            break;

        // RET
        case 0xD0:
            fprintf(debug_output_file, "%d Bytes, Desc: RET NC\n", 1);
            break;

        // JP
        case 0xC3:
            fprintf(debug_output_file, "%d Bytes, Desc: JP n16\n", 3);
            break;
        
        default:
            fprintf(debug_output_file, "unknown, Desc: unknwon or unimplemented opcode\n");
            times_failed++;
            if(times_failed >= 3) {

                return false;
                fclose(debug_output_file);
            }
            break;
    }

    fclose(debug_output_file);
    return true;
}
#endif

// emulate gameboy opcodes
int emulate_instructions(gameboy_t* gameboy) 
{
    uint8_t opcode = gameboy->MMU.read(gameboy->registers.PC);
    uint8_t cycles = opcode_cycles[opcode];

    switch(opcode) 
    {
        // miscellaneous
        case 0x00:
            // NOP          LENGTH: 1               CYCLES: 4                DESC: Does nothing
            gameboy->registers.PC++;
            return cycles;
        case 0x2F:
            // CPL          LENGTH: 1               CYCLES: 4                DESC: inverts register A (bitwisse not)  
            gameboy->registers.A = ~gameboy->registers.A;
            gameboy->registers.PC++;
            return cycles;


        // INC
        case 0x03:
            // INC BC       LENGTH: 1                CYCLES: 4               DESC: increments register BC
            gameboy->registers.BC++;
            gameboy->registers.PC++;
            return cycles;
        case 0x04: {
            // INC B        LENGTH: 1                CYCLES: 4               DESC: increments register B
            bool half_carry = ((gameboy->registers.B & 0x0F) == 0x0F);

            gameboy->registers.B++;

            set_flag(Flag::Z, gameboy->registers.B == 0, gameboy->registers.F);
            set_flag(Flag::N, false, gameboy->registers.F);
            set_flag(Flag::H, half_carry, gameboy->registers.F);

            gameboy->registers.PC++;
            return cycles;
        }
        case 0x3C: {
            // INC A        LENGTH: 1                CYCLES: 4               DESC: increments register A
            bool half_carry = ((gameboy->registers.A & 0x0F) == 0x0F);

            gameboy->registers.A++;

            set_flag(Flag::Z, gameboy->registers.A == 0, gameboy->registers.F);
            set_flag(Flag::N, false, gameboy->registers.F);
            set_flag(Flag::H, half_carry, gameboy->registers.F);

            gameboy->registers.PC++;
            return cycles;
        }


        // LD
        case 0x02:
            // LD [BC], A   LENGTH: 1                CYCLES: 8              DESC: load value in E into byte pointed to by [BC]
            gameboy->MMU.write(gameboy->registers.BC, gameboy->registers.A);
            gameboy->registers.PC++;
            return cycles;
        case 0x16:
            // LD B, n8     LENGTH: 2                CYCLES: 8              DESC: load value n8 into register B
            gameboy->registers.PC++;
            gameboy->registers.B = fetch_byte(gameboy);
            return cycles;
        case 0x5C:
            // LD E, H      LENGTH: 1                CYCLES: 4              DESC: load value in H into register E
            gameboy->registers.E = gameboy->registers.H;
            gameboy->registers.PC++;
            return cycles;
        case 0x5F:
            // LD E, A      LENGTH: 1                CYCLES: 4              DESC: load value in A into register E
            gameboy->registers.E = gameboy->registers.A;
            gameboy->registers.PC++;
            return cycles;
        case 0x60:
            // LD H, B      LENGTH: 1                CYCLES: 4              DESC: load value in B into register H
            gameboy->registers.H =  gameboy->registers.B;
            gameboy->registers.PC++;
            return cycles;
        case 0x73:
            // LD [HL], E   LENGTH: 1                CYCLES: 8              DESC: load value in E into byte pointed to in [HL]
            gameboy->MMU.write(gameboy->registers.HL, gameboy->registers.E);
            gameboy->registers.PC++;
            return cycles;


        // RET
        case 0xD0:
            // RET NC       LENGTH: 1                CYCLES: 20              DESC: 
            if(!Flag::C) {
                gameboy->registers.PC = pop_word(gameboy);
                return cycles;
            }
            gameboy->registers.PC++;
            return 8;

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