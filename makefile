ROMS=$(wildcard roms/*.gb)

.PHONY: all run clean

all:
	mkdir -p bin
	
	g++ -I./headers	-o bin/rom_finder 				libraries/roms.cpp
	g++ -I./headers -o bin/emulator_core 			src/main.cpp

run: 
	bin/rom_finder $(ROMS)
	bin/emulator_core
	
clean:
	rm -rf bin/