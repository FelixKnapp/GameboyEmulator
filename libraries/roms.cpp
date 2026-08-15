#include <iostream>

int main(int argc, char** argv)
{
    if(!(argc > 1))
    {
        std::cout << "No ROM files found." << std::endl;
        return 1;
    }

    u_int16_t num_roms = argc - 1;
    std::string rom_names[num_roms];

    for(size_t i = 1; i <= num_roms; i++)
    {
        rom_names[i - 1] = argv[i];
        rom_names[i - 1].erase(0, 5);
        rom_names[i - 1].erase(rom_names[i - 1].length() - 3);
    }

    FILE* rom_header = fopen("headers/roms.h", "w");
    fprintf(rom_header, "#pragma once\n#include <iostream>\n#define NUM_ROMS %d\n\n", num_roms);
    fprintf(rom_header, "std::string rom_names[NUM_ROMS] = {\n");
    for(size_t i = 0; i < num_roms; i++)
    {
        if(i < (num_roms - 1))
        {
            fprintf(rom_header, " \"%s\", \n", rom_names[i].c_str());
        }
        else
        {
            fprintf(rom_header, " \"%s\"\n };", rom_names[i].c_str());
        }
    }
    return 0;
}