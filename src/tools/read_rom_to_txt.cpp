#include <iostream>
#include <vector>
#include <inttypes.h>

#define MCB_POSITION 0x147

int main(int argc, char** argv) 
{
    if (argc < 2) {
        printf("No ROM file was passed in\n");
        exit(EXIT_FAILURE);
    }

    if(argc > 3) {
        printf("Too man arguments! Pass in 1 ROM file and 1 target file\n");
        exit(EXIT_FAILURE);
    }

    FILE* file = fopen(argv[1], "rb");
    
    if(file == nullptr) {
        printf("Source File could not be opened\n");
        exit(EXIT_FAILURE);
    }

    fseek(file, 0 , SEEK_END);
    const size_t rom_size = ftell(file);
    rewind(file);

    std::vector<uint8_t> text(rom_size);

    fread(text.data(), 1, rom_size, file);
    fclose(file);

    file = fopen(argv[2], "wb");
    if (file == nullptr) {
        printf("Target file could not be opened\n");
    }

    fprintf(file, "ROM file: %s", argv[1]);
    fprintf(file, "MCB: 0x%02X\n", text.at(MCB_POSITION));
    
    for(uint32_t i = 0; i < text.size(); i++) {
        if (i == 0) {
            fprintf(file, "Address: 0x%05X, Opcode: 0x%02X, ", i, text.at(i));
        }
        else {
            if(text.size() > (i+1)) {
                if(i % 5 != 0) {
                    fprintf(file, "Address: 0x%05X, Opcode: 0x%02X, ", i, text.at(i));
                }
                else {
                    fprintf(file, "Address: 0x%05X, Opcode: 0x%02X\n", i, text.at(i));
                }
            }
            else {
                fprintf(file, "Address: 0x%05X, Opcode: 0x%02X\n", i, text.at(i));
            }
        }
    }
    
    return 0;
}
