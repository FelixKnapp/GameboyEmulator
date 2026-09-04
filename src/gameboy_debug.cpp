#include <gameboy.h>

#ifndef DEBUG
    #define DEBUG
#endif

#ifdef DEBUG
// print debug output for gameboy opcodes into file
bool emulate_instructions_debug_output(gameboy_t& gameboy, FILE* debug_output_file) 
{
    uint8_t opcode = gameboy.MMU.read(gameboy.reg.PC);
    uint8_t length = opcode_lengths.at(opcode);

    if(gameboy.opcode_prefix) 
    {
        fprintf(debug_output_file, "Line: %lld, Opcode: 0x%02X, Adress: 0x%04X, Length: 1 Byte,  ", gameboy.debug_lines, opcode, gameboy.reg.PC);

        switch(opcode) 
        {
            // RL
            case 0x12:
                fprintf(debug_output_file, "Desc: RL D");
                break;
            // SLA
            case 0x23:
                fprintf(debug_output_file, "Desc: SLA E");
                break;
            case 0x27:
                fprintf(debug_output_file, "Desc: SLA A");
                break;
            // SRL
            case 0x3F:
                fprintf(debug_output_file, "Desc: SRL A");
                break;
            // SWAP
            case 0x37:
                fprintf(debug_output_file, "Desc: SWAP A");
                break;
            // BIT
            case 0x7E:
                fprintf(debug_output_file, "Desc: BIT 7, [HL]");
                break;
            case 0x7F:
                fprintf(debug_output_file, "Desc: BIT 7, A");
                break;
            // RES
            case 0x87:
                fprintf(debug_output_file, "Desc: RES 0, A");
                break;

            default:
                fprintf(debug_output_file, "Desc: unknown or unimplemented opcode, PREFIXED\n");
                return false;
                break;
        }
        
        fprintf(debug_output_file, ", PREFIXED\n");
        return true;
    }
    
    fprintf(debug_output_file, "Line: %lld, Opcode: 0x%02X, Adress: 0x%04X, Length: %d Bytes, ", gameboy.debug_lines, opcode, gameboy.reg.PC, length);

    switch(opcode) 
    {
        // miscellaneous
        case 0x00:
            fprintf(debug_output_file, "Desc: NOP\n");
            break;
        case 0x37:
            fprintf(debug_output_file, "Desc: SCF\n");
            break;
        case 0x2F:
            fprintf(debug_output_file, "Desc: CPL\n");
            break;
        case 0x76:
            fprintf(debug_output_file, "Desc: HALT\n"); 
            break;
        case 0xF3:
            fprintf(debug_output_file, "Desc: DI\n");
            break;
        case 0xFB:
            fprintf(debug_output_file, "Desc: EI\n");
            break;
        case 0x27:
            fprintf(debug_output_file, "Desc: DAA\n");
            break;
        case 0x07:
            fprintf(debug_output_file, "Desc: RLA\n");
            break;

        // PREFIX
        case 0xCB: 
            fprintf(debug_output_file, "Desc: PREFIX\n");
            break;

        // SBC 
        case 0xDE: 
            fprintf(debug_output_file, "Desc: SBC A, n8\n");
            break;

        // INC
        case 0x03:
            fprintf(debug_output_file, "Desc: INC BC\n");
            break;
        case 0x04:
            fprintf(debug_output_file, "Desc: INC B\n");
            break;
        case 0x13:
            fprintf(debug_output_file, "Desc: INC DE\n");
            break;
        case 0x23:
            fprintf(debug_output_file, "Desc: INC HL\n");
            break;
        case 0x2C:
            fprintf(debug_output_file, "Desc: INC L\n");
            break;
        case 0x34:
            fprintf(debug_output_file, "Desc: INC [HL]\n");
            break;
        case 0x3C:
            fprintf(debug_output_file, "Desc: INC A\n");
            break;
        case 0x0C:
            fprintf(debug_output_file, "Desc: INC C\n");
            break;
        case 0x1C:
            fprintf(debug_output_file, "Desc: INC E\n");
            break;

        // DEC
        case 0x05:
            fprintf(debug_output_file, "Desc: DEC B\n");
            break;
        case 0x0D:
            fprintf(debug_output_file, "Desc: DEC C\n");
            break;
        case 0x1D:
            fprintf(debug_output_file, "Desc: DEC E\n");
            break;
        case 0x2D:
            fprintf(debug_output_file, "Desc: DEC L\n");
            break;
        case 0x3D:
            fprintf(debug_output_file, "Desc: DEC A\n");
            break;
        case 0x35:
            fprintf(debug_output_file, "Desc: DEC [HL]\n");
            break;
        case 0x0B:
            fprintf(debug_output_file, "Desc: DEC BC\n");
            break;
        case 0x1B:
            fprintf(debug_output_file, "Desc: DEC DE\n");
            break;
        case 0x2B:
            fprintf(debug_output_file, "Desc: DEC HL\n");
            break;
        case 0x3B:
            fprintf(debug_output_file, "Desc: DEC SP\n");
            break;

        // ADD
        case 0x09:
            fprintf(debug_output_file, "Desc: ADD HL, BC\n");
            break;
        case 0x19:
            fprintf(debug_output_file, "Desc: ADD HL, DE\n");
            break;
        case 0x86:
            fprintf(debug_output_file, "Desc: ADD A, [HL]\n");
            break;
        case 0xC6:
            fprintf(debug_output_file, "Desc: ADD A, n8\n");
            break;
        case 0x83:
            fprintf(debug_output_file, "Desc: ADD A, E\n");
            break;
        case 0x85:
            fprintf(debug_output_file, "Desc: ADD A, L\n");
            break;

        // SUB
        case 0x96:
            fprintf(debug_output_file, "Desc: SUB A, [HL]\n");
            break;
        case 0xD6:
            fprintf(debug_output_file, "Desc: SUB A, n8\n");
            break;
        
        // AND
        case 0xA1:
            fprintf(debug_output_file, "Desc: AND A, C\n");
            break;     
        case 0xA7:
            fprintf(debug_output_file, "Desc: AND A, A\n");
            break;     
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
        case 0xB2:
            fprintf(debug_output_file, "Desc: OR A, D\n");
            break; 
        case 0xB3:
            fprintf(debug_output_file, "Desc: OR A, E\n");
            break; 
        case 0xB4:
            fprintf(debug_output_file, "Desc: OR A, H\n");
            break; 
        case 0xB5:
            fprintf(debug_output_file, "Desc: OR A, L\n");
            break; 
        case 0xB6:
            fprintf(debug_output_file, "Desc: OR A, [HL]\n");
            break; 
        case 0xF6:
            fprintf(debug_output_file, "Desc: OR A, n8\n");
            break; 

        // XOR
        case 0xA9:
            fprintf(debug_output_file, "Desc: XOR A, C\n");
            break;  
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
        case 0x11:
            fprintf(debug_output_file, "Desc: LD DE, n16\n");
            break;
        case 0x12:
            fprintf(debug_output_file, "Desc: LD [DE], A\n");
            break;
        case 0x16:
            fprintf(debug_output_file, "Desc: LD D, n8\n");
            break;
        case 0x1A:
            fprintf(debug_output_file, "Desc: LD A, [DE]\n");
            break;
        case 0x1E:
            fprintf(debug_output_file, "Desc: LD E, n8\n");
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
        case 0x3A:
            fprintf(debug_output_file, "Desc: LD A, [HL-]\n");
            break;
        case 0x31:
            fprintf(debug_output_file, "Desc: LD SP, n16\n");
            break;
        case 0x32:
            fprintf(debug_output_file, "Desc: LD [HL-], A\n");
            break;
        case 0x36:
            fprintf(debug_output_file, "Desc: LD [HL], n8\n");
            break;
        case 0x3E:
            fprintf(debug_output_file, "Desc: LD A, n8\n");
            break;
        case 0x44:
            fprintf(debug_output_file, "Desc: LD B, H\n");
            break;
        case 0x46:
            fprintf(debug_output_file, "Desc: LD B, [HL]\n");
            break;
        case 0x47:
            fprintf(debug_output_file, "Desc: LD B, A\n");
            break;
        case 0x48:
            fprintf(debug_output_file, "Desc: LD C, B\n");
            break;
        case 0x4D:
            fprintf(debug_output_file, "Desc: LD C, L\n");
            break;
        case 0x4E:
            fprintf(debug_output_file, "Desc: LD C, [HL]\n");
            break;
        case 0x4F:
            fprintf(debug_output_file, "Desc: LD C, A\n");
            break;
        case 0x52:
            fprintf(debug_output_file, "Desc: LD D, D\n");
            break;
        case 0x53:
            fprintf(debug_output_file, "Desc: LD D, E\n");
            break;
        case 0x54:
            fprintf(debug_output_file, "Desc: LD D, H\n");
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
        case 0x5D:
            fprintf(debug_output_file, "Desc: LD E, L\n");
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
        case 0x61:
            fprintf(debug_output_file, "Desc: LD H, C\n");
            break;
        case 0x62:
            fprintf(debug_output_file, "Desc: LD H, D\n");
            break;
        case 0x67:
            fprintf(debug_output_file, "Desc: LD H, A\n");
            break;
        case 0x69:
            fprintf(debug_output_file, "Desc: LD L, C\n");
            break;
        case 0x6B:
            fprintf(debug_output_file, "Desc: LD L, E\n");
            break;
        case 0x6E:
            fprintf(debug_output_file, "Desc: LD L, [HL]\n");
            break;
        case 0x6F:
            fprintf(debug_output_file, "Desc: LD L, A\n");
            break;
        case 0x70:
            fprintf(debug_output_file, "Desc: LD [HL], B\n");
            break;
        case 0x71:
            fprintf(debug_output_file, "Desc: LD [HL], C\n");
            break;
        case 0x72:
            fprintf(debug_output_file, "Desc: LD [HL], D\n");
            break;
        case 0x73:
            fprintf(debug_output_file, "Desc: LD [HL], E\n");
            break;
        case 0x77:
            fprintf(debug_output_file, "Desc: LD [HL], A\n");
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
        case 0x7B:
            fprintf(debug_output_file, "Desc: LD A, E\n");
            break;
        case 0x7C:
            fprintf(debug_output_file, "Desc: LD A, H\n");
            break;
        case 0x7D:
            fprintf(debug_output_file, "Desc: LD A, L\n");
            break;
        case 0x7E:
            fprintf(debug_output_file, "Desc: LD A, [HL]\n");
            break;
        case 0x7F:
            fprintf(debug_output_file, "Desc: LD A, A\n");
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
        case 0xB9:
            fprintf(debug_output_file, "Desc: CP A, C\n");
            break;
        case 0xBE:
            fprintf(debug_output_file, "Desc: CP A, [HL]\n");
            break;
        case 0xFE:
            fprintf(debug_output_file, "Desc: CP A, n8\n");
            break;

        // CALL
        case 0xCD:
            fprintf(debug_output_file, "Desc: CALL n16\n");
            break;

        // RST
        case 0xC7:
            fprintf(debug_output_file, "Desc: RST 0x0000\n");
            break;
        case 0xD7:
            fprintf(debug_output_file, "Desc: RST 0x0010\n");
            break;
        case 0xE7:
            fprintf(debug_output_file, "Desc: RST 0x0020\n");
            break;
        case 0xF7:
            fprintf(debug_output_file, "Desc: RST 0x0030\n");
            break;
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
        case 0xC8:
            fprintf(debug_output_file, "Desc: RET Z\n");
            break;
        case 0xC0:
            fprintf(debug_output_file, "Desc: RET NZ\n");
            break;
        case 0xC9:
            fprintf(debug_output_file, "Desc: RET\n");
            break;
        case 0xD0:
            fprintf(debug_output_file, "Desc: RET NC\n");
            break;
        case 0xD9:
            fprintf(debug_output_file, "Desc: RETI\n");
            break;

        // PUSH
        case 0xC5:
            fprintf(debug_output_file, "Desc: PUSH BC\n");
            break;
        case 0xD5:
            fprintf(debug_output_file, "Desc: PUSH DE\n");
            break;
        case 0xE5:
            fprintf(debug_output_file, "Desc: PUSH HL\n");
            break;
        case 0xF5:
            fprintf(debug_output_file, "Desc: PUSH AF\n");
            break;
        
        // POP
        case 0xC1:
            fprintf(debug_output_file, "Desc: POP BC\n");
            break;
        case 0xD1:
            fprintf(debug_output_file, "Desc: POP DE\n");
            break;
        case 0xE1:
            fprintf(debug_output_file, "Desc: POP HL\n");
            break;
        case 0xF1:
            fprintf(debug_output_file, "Desc: POP AF\n");
            break;

        // JP
        case 0xC2:
            fprintf(debug_output_file, "Desc: JP NZ n16\n");
            break;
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
        case 0x18:
            fprintf(debug_output_file, "Desc: JR e8\n");
            break;
        case 0x20:
            fprintf(debug_output_file, "Desc: JR NZ e8\n");
            break;
        case 0x28:
            fprintf(debug_output_file, "Desc: JR Z e8\n");
            break;
        case 0x30:
            fprintf(debug_output_file, "Desc: JR NC e8\n");
            break;
        case 0x38:
            fprintf(debug_output_file, "Desc: JR C e8\n");
            break;

        // RR
        case 0x1F:
            fprintf(debug_output_file, "Desc: RRA\n");
            break;
        
        default:
            fprintf(debug_output_file, "Desc: unknown or unimplemented opcode\n");
            return false;
            break;
    }
    return true;
}
#endif
